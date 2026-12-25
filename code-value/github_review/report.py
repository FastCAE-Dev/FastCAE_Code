"""Single-file local HTML. Repository and model text are escaped at the boundary."""
from __future__ import annotations

from collections import Counter
from datetime import datetime
from html import escape
from pathlib import PurePosixPath
from urllib.parse import quote

from .agent import Result, diff_rows
from .github import Snapshot

LEVEL = {"high": "高", "medium": "中", "low": "低"}
STYLE = """
*{box-sizing:border-box}body{margin:0;color:#203449;background:#f4f6f9;font:15px/1.65 "Segoe UI","Microsoft YaHei UI",sans-serif}
a{color:#07675f;text-underline-offset:3px;overflow-wrap:anywhere}main,.top{max-width:1120px;margin:auto;padding:0 34px}
header{background:#102b40;color:white}header a{color:#85e1d1}.top{display:flex;justify-content:space-between;align-items:center;padding-block:19px;gap:15px}
.brand{font:700 17px "Segoe UI",sans-serif;letter-spacing:.5px}.brand b{color:#7ce2c8;margin-right:10px}
.dim,small{color:#586c7e;font-size:13px}nav{display:flex;gap:20px;flex-wrap:wrap}nav a{text-decoration:none;font-size:14px}
h1{font-size:30px;line-height:1.32;margin:10px 0;overflow-wrap:anywhere}h2{font-size:21px;margin:32px 0 12px}h3{font-size:17px;margin:0}
.intro{padding:30px 0 22px}.eyebrow{color:#0a7467;font-weight:650;letter-spacing:.6px}.meta{overflow-wrap:anywhere;margin-top:10px}
.panel,article,.metrics{background:#fff;border:1px solid #dce3eb;border-radius:12px;overflow:hidden}
.metrics{display:grid;grid-template-columns:repeat(4,1fr)}.stat{padding:17px 22px;border-right:1px solid #e1e7ef}.stat:last-child{border:0}
.stat strong{display:block;font:650 26px/1.45 "Segoe UI",sans-serif}.green{color:#057365}.red{color:#ac3941}
.note{padding:14px 20px;margin:14px 0;background:#fff4da;color:#79500d;border-radius:9px}
.notice{background:#e1f3ef;color:#145953}.row,.title,summary{display:flex;align-items:center;gap:12px;flex-wrap:wrap}
.title{justify-content:space-between;margin:26px 0 12px}.title h2{margin:0}.row{padding:13px 20px}.row+.row,details+details{border-top:1px solid #e7edf2}
.row>span:last-child,.push{margin-left:auto}.chip,button{border-radius:6px;font-size:13px;font-weight:600;padding:4px 10px}
.chip{background:#e8edf5;color:#364b60}.high{background:#fee5e5;color:#9a242e}.medium{background:#fff0d6;color:#8b5006}.low{background:#e5f0ff;color:#27549a}
button{cursor:pointer;background:white;border:1px solid #ccd6e0;color:#3f5569;font-family:inherit}
button[aria-pressed=true]{background:#155c58;color:white;border-color:#155c58}.filters{display:flex;gap:6px;flex-wrap:wrap}
article{margin:12px 0;padding:19px 22px;overflow-wrap:anywhere}article p{margin:8px 0}article strong{color:#35546a}
.loc{display:block;font:13px/1.65 Consolas,monospace;margin:10px 0}pre,.source{background:#142e43;color:#ecf6ff;overflow:auto;font:13px/1.6 Consolas,monospace}
pre{padding:11px 15px;border-radius:7px;white-space:pre-wrap;overflow-wrap:anywhere;margin:8px 0 12px}
summary{padding:15px 20px;cursor:pointer;overflow-wrap:anywhere}summary:before{content:'›';font:bold 20px/1 monospace;color:#157a72}
details[open]>summary:before{transform:rotate(90deg)}summary:hover{background:#f8fbfd}.path{flex:1;min-width:120px}
.source{max-height:420px;tab-size:4}.source span{display:block;white-space:pre;min-width:max-content;padding-right:16px}
.source span:target,.source .focus{background:#6e5017;color:white}.source i{display:inline-block;width:68px;padding-right:14px;text-align:right;opacity:.72;font-style:normal}
.add{color:#9aefcc}.del{color:#ffb1ac}code{font:14px Consolas,monospace}ol{margin:0 22px 18px;padding-left:28px}
li{margin:4px 0}footer{border-top:1px solid #d4e0e8;margin-top:36px;padding:22px 0 45px;overflow-wrap:anywhere}
[hidden]{display:none!important}#empty{padding:16px 20px}a:focus-visible,button:focus-visible,summary:focus-visible{outline:3px solid #28ad95}
@media(max-width:730px){main,.top{padding-inline:16px}.top{flex-wrap:wrap}h1{font-size:23px}.metrics{grid-template-columns:1fr 1fr}.stat{padding:12px 14px}.row{align-items:flex-start}.row>span:last-child{margin:0}.path{min-width:75%}}
@media print{body{background:white;color:black}header,button,nav,.filters,.source{display:none}article,.metrics{break-inside:avoid}pre{color:black;background:#eee}a{text-decoration:none}article[hidden]{display:block!important}}
"""
SCRIPT = """
const byId=id=>document.getElementById(id);
document.querySelectorAll('button[data-filter]').forEach(button=>button.onclick=()=>{
  document.querySelectorAll('button[data-filter]').forEach(b=>b.setAttribute('aria-pressed',String(b===button)));
  document.querySelectorAll('article').forEach(a=>a.hidden=button.dataset.filter!=='all'&&a.dataset.level!==button.dataset.filter);
});
function reveal(){
  const line=byId(location.hash.substring(1));
  if(!line || !line.closest('.source')) return;
  document.querySelectorAll('.focus').forEach(e=>e.classList.remove('focus'));
  line.closest('details').open=true;
  line.classList.add('focus');
  line.scrollIntoView({block:'center'});
}
window.addEventListener('hashchange',reveal);
reveal();
"""


def render(snapshot: Snapshot, result: Result) -> str:
    pr = snapshot.pr
    repo = f"https://github.com/{snapshot.repo}"
    url = f"{repo}/pull/{pr.number}"
    levels = Counter(x.severity for x in result.issues)
    by_file = Counter(x.file for x in result.issues)
    file_rows = []
    added = removed = 0
    for i, c in enumerate(snapshot.changes, 1):
        path = c.entry.file_path
        rows = list(diff_rows(c.entry.diff))
        plus = sum(k == "+" for k, _, _ in rows)
        minus = sum(k == "-" for k, _, _ in rows)
        added += plus
        removed += minus
        lines = []
        last = None
        for kind, n, text in rows:
            side, css = {"+": ("new", "add"), "-": ("old", "del"), " ": ("ctx", "")}[kind]
            if last is not None and n > last + 1:
                lines.append('<span><i>···</i></span>')
            last = n
            lines.append(f'<span id="f{i}-{side}-{n}" class="{css}"><i>{kind}{n}</i>{escape(text)}</span>')
        state = {"added": "新增", "deleted": "删除", "modified": "修改"}[c.entry.change_kind]
        label = escape(c.skipped) if c.skipped else f"{by_file[i]} 条意见"
        file_rows.append(f"""<details><summary><small>{i:02} · {state}</small><span class="path">{escape(path)}</span>
            <code class="green">+{plus}</code><code class="red">−{minus}</code><small>{label}</small></summary>
            <div class="source">{''.join(lines)}</div></details>""")
    cards = []
    for f in result.issues:
        path = snapshot.changes[f.file-1].entry.file_path
        ref = pr.head if f.side == "new" else snapshot.base
        location = f"f{f.file}-{f.side}-{f.line}"
        version = "新" if f.side == "new" else "旧"
        cards.append(f"""<article data-level="{f.severity}"><div class="row" style="padding:0">
          <span class="chip {f.severity}">{LEVEL[f.severity]}优先级</span><h3>{escape(f.title)}</h3></div>
          <span class="loc"><a href="#{location}">{escape(PurePosixPath(path).name)} · {version} L{f.line}</a>
          &nbsp; <a href="{repo}/blob/{ref}/{quote(path)}#L{f.line}">GitHub ↗</a></span>
          <pre>{escape(f.evidence.strip())}</pre><p><strong>影响　</strong>{escape(f.impact)}</p>
          <p><strong>建议　</strong>{escape(f.suggestion)}</p></article>""")
    filters = ""
    if cards:
        filters = '<button data-filter="all" aria-pressed="true">全部 ' + str(len(cards)) + '</button>'
        filters += "".join(f'<button data-filter="{k}" aria-pressed="false">{label} {levels[k]}</button>'
                           for k, label in LEVEL.items() if levels[k])
    hints = {
        "无适用文件": "这个 PR 没有修改 .cpp、.h 或 .hpp 文件，未调用模型。",
        "没有可审查的文本": "范围内没有可读取的文本差异，请查看文件列表。",
        "待配置模型": "已取得提交和差异。请填写 code-value/.env 中的模型配置后重新审查。",
        "未启用模型": "本次只生成变更概览，尚未进行 AI 审查。",
        "审查完成": "审查结果供组员复核，合并前仍需执行测试。",
    }
    notice = hints.get(result.status, "部分变更尚未获得有效的审查结论，请复核或重试。")
    done = result.status == "审查完成"
    if not cards and done:
        notice = "本次审查没有报告明确问题。" + notice
    flags = "".join(f'<div class="note">{escape(w)}</div>' for w in result.warnings)
    commit_rows = "".join(f"""<div class="row"><a href="{repo}/commit/{c.commit_id}"><code>{c.commit_id[:8]}</code></a>
        <b>{escape(c.author_name)}</b><span class="path">{escape(c.commit_title)}</span>
        <small>{escape(c.commit_time.replace("T", " ")[:16])}</small></div>""" for c in snapshot.commits)
    trace = "".join(f"<li>{escape(v)}</li>" for v in result.events)
    trace = f'<div class="panel"><details><summary>工具调用记录 · {len(result.events)} 条</summary><ol>{trace}</ol></details></div>' if trace else ""
    rev = f'<a href="{repo}/commit/{pr.merged}">{pr.merged[:8]}</a>' if pr.merged else ""
    source = escape(pr.branch or "来源分支未知") + " → " + escape(pr.target)
    if pr.source != "GitHub REST" and not pr.merged:
        source = "以 main 为比较基线，目标分支未核实"
    author = f" · 提交 PR 的用户 {escape(pr.author)}" if pr.author else ""
    count = len(snapshot.changes)
    metric = str(len(cards)) if result.done else "—"
    when = datetime.now().astimezone().strftime("%Y-%m-%d %H:%M %z")
    return f"""<!doctype html><html lang="zh-CN"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; base-uri 'none'; form-action 'none'">
<title>PR #{pr.number} · {escape(snapshot.repo)} · Code Value</title><style>{STYLE}</style></head><body>
<header><div class="top"><div class="brand"><b>CV /</b> CODE VALUE</div>
<nav><a href="#review">审查意见</a><a href="#changes">代码差异</a><a href="#commits">提交记录</a><a href="{url}">GitHub ↗</a></nav></div></header>
<main><section class="intro"><div class="eyebrow">{escape(snapshot.repo)}　/　PR #{pr.number}　·　{escape(pr.state)}</div>
<h1>{escape(pr.title)}</h1><div class="meta">{source}{author}</div>
<div class="meta dim">比较 <code>{snapshot.base[:8]} → {pr.head[:8]}</code>　{('合并提交 ' + rev) if rev else ''}　·　{escape(pr.source)}</div></section>
<section class="metrics"><div class="stat"><small>范围内文件 / 全部文件</small><strong>{count} / {count+snapshot.excluded}</strong></div>
<div class="stat"><small>范围内变更行</small><strong><span class="green">+{added}</span>　<span class="red">−{removed}</span></strong></div>
<div class="stat"><small>已审查代码块 / 总数</small><strong>{result.done} / {result.total}</strong></div>
<div class="stat"><small>审查意见</small><strong>{metric}</strong></div></section>
<section id="review"><div class="title"><h2>审查意见</h2><div class="filters">{filters}</div></div>
<div class="note {'notice' if done else ''}"><b>{escape(result.status)}</b>　{escape(notice)}</div>{flags}
{''.join(cards)}</section>
<section id="changes"><h2>代码差异</h2>
<p class="dim">只检查 .cpp、.h、.hpp。已排除其他类型 {snapshot.excluded} 个文件。点击文件名展开差异，删除行使用旧版本行号。</p>
<div class="panel">{''.join(file_rows) or '<div class="row">没有匹配的文件</div>'}</div></section>
<section id="commits"><h2>提交记录 · {len(snapshot.commits)}</h2><div class="panel">{commit_rows}</div></section>
<h2>执行信息</h2><p class="dim">审查方式　{escape(result.model or '未调用模型')}　·　生成时间 {when}</p>{trace}
<footer class="dim">Code Value　/　仅供项目组内部复核。报告包含变更代码，请妥善保管。<br>PR HEAD　<code>{pr.head}</code></footer>
</main><script>{SCRIPT}</script></body></html>"""
