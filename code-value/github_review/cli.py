"""Command-line entry point for FastCAE GitHub pull request reviews."""
from __future__ import annotations

import argparse
import os
import sys
import webbrowser
from pathlib import Path
from urllib.parse import urlsplit

from dotenv import dotenv_values

from .agent import Agent
from .comments import publish, summary, validate_body
from .github import GitHub, ReviewError
from .report import render

ROOT = Path(__file__).resolve().parents[1]


def positive(value):
    number = int(value)
    if number < 1:
        raise argparse.ArgumentTypeError("请输入正整数")
    return number


def settings():
    # Read only the local profile. Never inherit an unrelated SDK's key or base URL.
    local = dotenv_values(ROOT / ".env", encoding="utf-8-sig", interpolate=False)
    return {k: (os.environ.get("CODE_VALUE_" + k) or local.get(k) or "").strip()
            for k in ("GITHUB_TOKEN", "GITHUB_COMMENT", "OPENAI_API_KEY", "OPENAI_BASE_URL", "OPENAI_MODEL")}


def model_client(cfg):
    import httpx
    from openai import OpenAI

    endpoint = cfg["OPENAI_BASE_URL"]
    address = urlsplit(endpoint)
    loopback = address.hostname in {"localhost", "127.0.0.1", "::1"}
    if (not address.hostname or address.username is not None or address.query or address.fragment
            or not (address.scheme == "https" or (address.scheme == "http" and loopback))):
        raise ReviewError("OPENAI_BASE_URL 请填写 HTTPS 接口根地址，本机回环地址也可以用 HTTP。")
    # Keep local model requests on the loopback interface even with a system proxy.
    client = OpenAI(
        base_url=endpoint,
        api_key=cfg["OPENAI_API_KEY"],
        timeout=90,
        max_retries=1,
        http_client=httpx.Client(trust_env=not loopback, follow_redirects=False),
    )

    def chat(messages):
        response = client.chat.completions.create(
            model=cfg["OPENAI_MODEL"],
            messages=messages,
            temperature=0.2,
            extra_body={"thinking": {"type": "disabled"}},
        )
        if not response.choices:
            raise RuntimeError("模型响应缺少可用的回复。")
        content = response.choices[0].message.content
        if not isinstance(content, str) or not content.strip():
            raise RuntimeError("模型响应正文为空。")
        return content

    return chat


def stdio_chat(messages):
    """An optional JSON-lines bridge for a human-supervised, already running agent."""
    import json
    print(json.dumps({"messages": messages}, ensure_ascii=False), flush=True)
    return input()


def main(argv=None):
    parser = argparse.ArgumentParser(description="Code Value · GitHub PR 代码质量审查")
    target = parser.add_mutually_exclusive_group()
    target.add_argument("--pr", type=positive, help="PR 编号，省略时使用编号最大的 PR")
    target.add_argument("--list", action="store_true", help="列出 GitHub PR，含已合并的记录")
    target.add_argument("--prompt", action="store_true", help="交互输入 PR 编号")
    parser.add_argument("--source", choices=["auto", "api", "git"], default="auto",
                        help="默认优先 GitHub REST，无法读取时使用 Git 引用")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--no-ai", action="store_true", help="仅生成差异概览，不请求模型")
    mode.add_argument("--stdio", action="store_true", help="通过标准输入输出与当前 Agent 交换 JSON")
    mode.add_argument("--publish-only", action="store_true", help="只发布当前提交已保存的评论，不调用模型")
    publish_mode = parser.add_mutually_exclusive_group()
    publish_mode.add_argument("--comment", action="store_true", help="审查完成后发布或更新 PR 评论")
    publish_mode.add_argument("--no-comment", action="store_true", help="只生成本地报告和评论预览")
    parser.add_argument("--max-calls", type=positive, default=80, help="模型调用轮数上限，默认 80")
    parser.add_argument("--open", action="store_true", help="生成后打开本地报告")
    args = parser.parse_args(argv)
    if args.publish_only and (args.list or args.no_comment or not (args.pr or args.prompt)):
        parser.error("--publish-only 需要指定 --pr 编号或 --prompt，且不能与 --no-comment 同用。")
    if args.no_ai and args.comment:
        parser.error("--no-ai 只生成本地概览，不能与 --comment 同用。")
    if args.prompt:
        value = input("请输入 PR 编号，直接回车审查编号最大的 PR > ").strip()
        if value:
            if not value.isascii() or not value.isdigit() or len(value) > 10 or int(value) < 1:
                parser.error("请输入有效的 PR 编号。")
            args.pr = int(value)
        elif args.publish_only:
            parser.error("补发评论必须明确指定 PR 编号。")

    def log(*values):
        print(*values, file=sys.stderr if args.stdio else sys.stdout, flush=True)

    try:
        cfg = settings()
        gh = GitHub(ROOT.parent, cfg["GITHUB_TOKEN"], args.source)
        log(f"正在读取 {gh.repo} 的 GitHub PR …")
        rows = gh.pulls(args.pr)
        if gh.notice:
            log(gh.notice)
        if args.list:
            for pr in rows:
                log(f"#{pr.number}  {pr.state}  {pr.head[:8]}  {pr.title}")
            return 0
        pr = rows[0]
        snap = gh.snapshot(pr)
        folder = ROOT / "reports"
        folder.mkdir(exist_ok=True)
        draft = folder / f"PR-{pr.number}-{pr.head[:8]}-comment.md"
        post = args.comment or (not args.no_comment and cfg.get("GITHUB_COMMENT", "").lower()
                                in {"1", "true", "yes", "on"})
        secrets = (cfg["OPENAI_API_KEY"], cfg["GITHUB_TOKEN"])

        def send(body):
            try:
                log(publish(gh, snap, body, secrets))
                return 0
            except ReviewError as exc:
                log(f"未能确认 PR 评论发布成功。{exc}")
                log(f"保留本地评论。修复后可在 code-value 目录执行 python review.py --pr {pr.number} --publish-only")
                return 3

        if args.publish_only:
            if not draft.is_file() or draft.is_symlink() or draft.stat().st_size > 65000:
                raise ReviewError(f"没有 PR #{pr.number} 当前提交 {pr.head[:8]} 的有效评论预览，请先完成审查。")
            return send(draft.read_text(encoding="utf-8-sig"))
        agent = Agent(gh, snap)
        log(f"PR #{pr.number}  {pr.title}\n{len(snap.commits)} 次提交，"
            f"{len(snap.changes)} 个范围内文件，排除 {snap.excluded} 个其他文件，"
            f"{len(agent.parts)} 个代码块。")
        chat, model, disabled = None, "", "待配置模型"
        warning = ""
        if args.no_ai:
            disabled = "未启用模型"
        elif args.stdio:
            chat, model = stdio_chat, "交互式 Agent（标准输入输出）"
        elif agent.parts and all(cfg[k] for k in ("OPENAI_BASE_URL", "OPENAI_MODEL", "OPENAI_API_KEY")):
            model = cfg["OPENAI_MODEL"]
            try:
                chat = model_client(cfg)
                log(f"使用 {model} 审查，最多 {args.max_calls} 轮。")
            except ReviewError as exc:
                warning = str(exc)
            except Exception as exc:
                warning = f"模型客户端初始化失败（{type(exc).__name__}），请检查依赖和配置。"
        result = agent.run(chat=chat, model=model, disabled=disabled, max_calls=args.max_calls,
                           progress=log)
        if warning:
            result.warnings.append(warning)
        for w in result.warnings:
            log(w)
        if result.status == "待配置模型":
            log(f"请填写 {ROOT / '.env'} 中的三个 OPENAI_ 配置项，当前仅生成变更概览。")
        suffix = ("interactive" if args.stdio else "review") if result.status == "审查完成" else (
            "incomplete" if chat and agent.parts else "overview")
        path = folder / f"PR-{pr.number}-{pr.head[:8]}-{suffix}.html"
        path.write_text(render(snap, result), encoding="utf-8")
        log(f"{result.status}  {result.done}/{result.total} 块", f"审查意见 {len(result.issues)} 条" if result.done else "")
        log(f"HTML 报告  {path}")
        if args.open:
            webbrowser.open(path.as_uri())
        if result.status == "审查完成":
            body = summary(snap, result)
            validate_body(snap, body, secrets)
            draft.write_text(body + "\n", encoding="utf-8")
            log(f"评论预览  {draft}")
            if post:
                return send(body)
        elif post and not args.no_ai:
            log("本次没有完整的审查结论，未发布或修改 GitHub 评论。")
        return 0 if result.status in ("审查完成", "无适用文件", "未启用模型") else 2
    except (ReviewError, OSError, UnicodeError) as exc:
        print(f"无法完成审查。{exc}", file=sys.stderr)
        return 1
