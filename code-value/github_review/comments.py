"""Publish a version-checked PR summary, optionally linking a private PR artifact."""
from __future__ import annotations

import re
from collections import Counter
from html import escape, unescape
from pathlib import PurePosixPath
from urllib.parse import quote

import requests

from .agent import Result, diff_rows
from .github import GitHub, ReviewError, Snapshot
from .report import LEVEL, SCRIPT

MARKER = "<!-- code-value:github-review:v1 -->"
MAX_BYTES = 60000
REPORT_NAME = "Code-Value.html"


def header(snap: Snapshot):
    return (f"{MARKER}\n"
            f"<!-- {snap.repo} pull/{snap.pr.number} {snap.base}..{snap.pr.head} -->\n")


def plain(text: str, limit: int) -> str:
    """Treat the model's output as text, not instructions, mentions or Markdown links."""
    value = " ".join(text.split())
    if len(value) > limit:
        value = value[:limit-1] + "…"
    value = value.replace("@", "＠").replace("://", "：//")
    value = re.sub(r"(?i)\bwww\.", "www．", value)
    return re.sub(r"([\\\x60*_\[\]~|#])", r"\\\1", escape(value, quote=False))


def summary(snap: Snapshot, result: Result) -> str:
    if (result.status != "审查完成" or not result.total or result.done != result.total
            or result.warnings or not snap.changes or any(c.skipped for c in snap.changes)):
        raise ReviewError("仅完整审查可以生成待发布的评论。")
    counts = Counter(k for c in snap.changes for k, _, _ in diff_rows(c.entry.diff))
    count = len(snap.changes)
    repo = f"https://github.com/{snap.repo}"
    intro = (header(snap) + "## Code Value · C++ 代码审查\n\n"
             f"本次审查基于 [{snap.pr.head[:8]}]({repo}/commit/{snap.pr.head})，"
             f"覆盖 {len(snap.commits)} 次提交中的 {count} 个 C++ 文件（共 {count + snap.excluded} 个变更文件）。\n\n"
             "| 范围内增删行 | 已审查代码块 | 待复核意见 |\n"
             "| --- | --- | --- |\n"
             f"| +{counts['+']} / −{counts['-']} | {result.done} / {result.total} | {len(result.issues)} |\n")
    parts = [intro]
    used = len(intro.encode())
    for index, issue in enumerate(result.issues, 1):
        file = snap.changes[issue.file-1].entry.file_path
        ref = snap.pr.head if issue.side == "new" else snap.base
        side = "旧版 " if issue.side == "old" else ""
        link = f"{repo}/blob/{ref}/{quote(file)}#L{issue.line}"
        name = plain(PurePosixPath(file).name, 120)
        item = (f"\n### {index}. {plain(issue.title, 130)}\n\n"
                f"**{LEVEL[issue.severity]}优先级** · [{name} · {side}L{issue.line}]({link})\n\n"
                f"{plain(issue.impact, 500)}\n\n**建议**　{plain(issue.suggestion, 500)}\n")
        used += len(item.encode())
        if used > MAX_BYTES - 600:
            parts.append(f"\n篇幅有限，另有 {len(result.issues)-index+1} 条意见请在本地完整报告中查看。\n")
            break
        parts.append(item)
    if not result.issues:
        parts.append("\n本次静态审查没有发现需要提出的明确问题。\n")
    parts.append("\n---\n仅检查 \x60.cpp\x60、\x60.h\x60、\x60.hpp\x60 的变更。AI 意见供组员复核，合并前仍需运行测试。")
    return "".join(parts)


def validate_body(snap, body, secrets=()):
    if (not body.startswith(header(snap)) or not body[len(header(snap)):].strip()
            or len(body.encode()) > MAX_BYTES):
        raise ReviewError("评论与本次 PR 或提交不匹配、内容为空或过长，请重新审查。")
    _check_sensitive(body, secrets)


def _check_sensitive(text, secrets):
    if (any(secret and len(secret) > 5 and secret in text for secret in secrets)
            or re.search(r"(?i)\b(?:github_pat_|gh[pousr]_|sk-)[a-z0-9_-]{16,}|file://|[A-Za-z]:\\"
                         r"|-----BEGIN [A-Z ]*PRIVATE KEY-----", text)):
        raise ReviewError("评论或报告可能包含密钥或本机路径，已停止发布。请检查本地内容。")


def _validate_report(snap, html, secrets):
    # Check the complete report, including the escaped code, not just the summary.
    _check_sensitive(unescape(html), secrets)
    if (not html.startswith("<!doctype html>") or any(c.skipped for c in snap.changes)
            or not snap.changes or "<b>审查完成</b>" not in html
            or f"<title>PR #{snap.pr.number} · {escape(snap.repo)} · Code Value</title>" not in html
            or f"比较 <code>{snap.base[:8]} → {snap.pr.head[:8]}</code>" not in html
            or f"PR HEAD　<code>{snap.pr.head}</code>" not in html
            or html.count("<script") != 1 or f"<script>{SCRIPT}</script>" not in html):
        raise ReviewError("HTML 报告不完整或与本次 PR、提交、模板不匹配，未上传。")


def _request(gh: GitHub, method, path, *, params=None, body=None, payload=None):
    if not gh.token:
        raise ReviewError("请先在 code-value/.env 填写 GITHUB_TOKEN。")
    try:
        r = requests.request(method, "https://api.github.com/" + path,
                             headers={"Authorization": "Bearer " + gh.token,
                                      "Accept": "application/vnd.github+json",
                                      "X-GitHub-Api-Version": "2026-03-10"},
                             params=params, json={"body": body} if body is not None else payload,
                             timeout=(6, 25), allow_redirects=False)
        if r.status_code not in {"POST": (201,), "PUT": (200, 201)}.get(method, (200,)):
            tip = {401: "令牌无效或过期。", 403: "请检查 Pull requests 读写权限、组织审批与限流状态。",
                   404: "请检查令牌的资源所有者、所选仓库和 PR 编号。",
                   413: "HTML 报告超过 GitHub 接收上限，可使用 --summary-only。",
                   422: "请核对报告大小、评论内容与 PR 的发布限制。"}.get(r.status_code, "请检查网络和 GitHub 服务。")
            raise ReviewError(f"GitHub HTTP {r.status_code}。{tip}")
        return r.json(), "next" in r.links
    except (requests.RequestException, ValueError) as exc:
        raise ReviewError("GitHub 请求或响应异常，未能确认发布结果。可用 --publish-only 重新核对。") from exc


def _check_version(gh, snap):
    current = gh._api(snap.pr.number)
    if (len(current) != 1 or current[0].number != snap.pr.number or current[0].head != snap.pr.head
            or gh.comparison_base(current[0]) != snap.base):
        raise ReviewError("PR 的提交或比较基线已变化，本次结果不会发布，请重新审查。")


def _report_link(gh, snap, uid, html):
    repo, _ = _request(gh, "GET", f"repos/{gh.repo}")
    if (not isinstance(repo, dict) or repo.get("private") is not True
            or repo.get("full_name") != gh.repo):
        raise ReviewError("未确认目标为指定私有仓库，HTML 仅保留在本机。")
    path = f"repos/{gh.repo}/pulls/{snap.pr.number}/artifacts"
    own = []
    page = 1
    while True:
        rows, more = _request(gh, "GET", path, params={"per_page": 100, "page": page, "commit_oid": "all"})
        if not isinstance(rows, list):
            raise ReviewError("无法核对已有 HTML 报告。")
        own.extend(row for row in rows if row.get("name") == REPORT_NAME
                   and (row.get("creator") or {}).get("id") == uid)
        if not more:
            break
        page += 1
    if len(own) > 1 or (own and own[0].get("type") != "embedded_html"):
        raise ReviewError("同名 PR 报告冲突，请先检查 Artifacts 页。")

    def matches(row):
        return (isinstance(row, dict) and row.get("name") == REPORT_NAME
                and (row.get("creator") or {}).get("id") == uid
                and row.get("type") == "embedded_html" and row.get("commit_oid") == snap.pr.head
                and (row.get("body") or "").replace("\r\n", "\n") == html)

    item = own[0] if own else None
    if not matches(item):
        _check_version(gh, snap)
        item, _ = _request(gh, "PUT", f"{path}/{REPORT_NAME}",
                           payload={"type": "embedded_html", "body": html, "commit_oid": snap.pr.head})
    if (not matches(item) or type(item.get("number")) is not int or item["number"] < 1
            or (own and item["number"] != own[0].get("number"))):
        raise ReviewError("GitHub 未能确认 HTML 报告的内容和版本，未写入评论链接。")
    return f"https://github.com/{gh.repo}/pull/{snap.pr.number}/artifacts/{item['number']}"


def publish(gh: GitHub, snap: Snapshot, body: str, secrets=(), *, report_html=None) -> str:
    """Find our own marker on this PR, then recheck the head immediately before writing."""
    if gh.repo != snap.repo:
        raise ReviewError("仓库与审查结果不符。")
    body = body.rstrip()
    secrets = (gh.token, *secrets)
    validate_body(snap, body, secrets)
    if report_html is not None:
        _validate_report(snap, report_html, secrets)
    user, _ = _request(gh, "GET", "user")
    uid = user.get("id") if isinstance(user, dict) else None
    if type(uid) is not int:
        raise ReviewError("无法核实当前 GitHub 账号。")
    number = snap.pr.number
    path = f"repos/{gh.repo}/issues/{number}/comments"
    page, matches = 1, []
    while True:
        rows, more = _request(gh, "GET", path, params={"per_page": 100, "page": page})
        if not isinstance(rows, list):
            raise ReviewError("无法读取 PR 已有评论，未发布。")
        for row in rows:
            if ((row.get("user") or {}).get("id") == uid and
                    (row.get("body") or "").replace("\r\n", "\n").startswith(MARKER + "\n")):
                matches.append(row)
        if not more:
            break
        page += 1
    if len(matches) > 1:
        raise ReviewError("发现当前账号的多条 Code Value 评论，请先人工核对。")
    existing = matches[0] if matches else None
    report_info = ""
    if report_html is not None:
        url = _report_link(gh, snap, uid, report_html)
        anchor = "## Code Value · C++ 代码审查\n\n"
        line = f"**[查看完整 HTML 审查报告]({url})** · 含代码差异、审查意见和提交记录"
        body = (body.replace(anchor, anchor + line + "\n\n", 1) if anchor in body
                else body + "\n\n" + line)
        validate_body(snap, body, secrets)
        report_info = f"\nHTML 报告  {url}"
    _check_version(gh, snap)
    def link(cid):
        return f"https://github.com/{gh.repo}/pull/{number}#issuecomment-{cid}"

    if existing:
        cid = existing.get("id")
        if type(cid) is not int:
            raise ReviewError("无法核实旧评论 ID，未修改。")
        if existing["body"].replace("\r\n", "\n").rstrip() == body:
            return f"内容未变化，保留原评论  {link(cid)}" + report_info
        method = "PATCH"
        path = f"repos/{gh.repo}/issues/comments/{cid}"
    else:
        method = "POST"
    saved, _ = _request(gh, method, path, body=body)
    if (not isinstance(saved, dict) or type(saved.get("id")) is not int
            or (existing and saved["id"] != existing["id"])
            or (saved.get("user") or {}).get("id") != uid
            or (saved.get("body") or "").replace("\r\n", "\n").rstrip() != body):
        raise ReviewError("GitHub 已响应，未确认评论内容。请检查 PR 讨论区。")
    action = "已更新" if existing else "已发布"
    return f"{action} GitHub PR 评论  {link(saved['id'])}" + report_info
