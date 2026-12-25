"""Use GitHub's API for metadata and real Git objects for complete, pinned diffs."""
from __future__ import annotations

import os
import re
import subprocess
from dataclasses import dataclass, field
from pathlib import Path

import requests

from .models import CommitMetadata, DiffEntry


class ReviewError(Exception):
    pass


@dataclass
class Pull:
    number: int
    title: str
    state: str
    head: str
    base: str
    branch: str = ""
    target: str = "main"
    author: str = ""
    merged: str = ""
    source: str = "GitHub REST"


@dataclass
class Change:
    entry: DiffEntry
    before: str
    after: str
    skipped: str = ""


@dataclass
class Snapshot:
    repo: str
    pr: Pull
    base: str
    commits: list[CommitMetadata]
    changes: list[Change] = field(default_factory=list)
    excluded: int = 0


def is_cpp(path: str) -> bool:
    return Path(path).suffix.lower() in {".cpp", ".h", ".hpp"}


def check_sha(value):
    if not isinstance(value, str) or not re.fullmatch("[a-f0-9]{40}", value):
        raise ReviewError("GitHub 返回了无效的提交号。")
    return value


def decode(data):
    try:
        return data.decode("utf-8")
    except UnicodeDecodeError:
        return data.decode("gb18030", errors="replace")


class GitHub:
    def __init__(self, root: Path, token="", source="auto"):
        self.root = root
        self.token = token
        self.source = source
        self.notice = ""
        origin = self.git("remote", "get-url", "origin").decode().strip()
        match = re.fullmatch(
            r"(?:https://github\.com/|git@github\.com:|ssh://git@github\.com/)"
            r"([\w.-]+/[\w.-]+?)(?:\.git)?/?", origin, re.I | re.ASCII)
        if not match:
            raise ReviewError("请在 GitHub 项目根目录下放置 code-value，检查父项目的 origin。")
        self.repo = match[1]

    def git(self, *args, optional=False):
        try:
            proc = subprocess.run(
                ["git", "--no-pager", "--literal-pathspecs", "-C", str(self.root), *args],
                env={k: v for k, v in os.environ.items()
                     if k not in {"GITHUB_TOKEN", "GH_TOKEN", "OPENAI_API_KEY",
                                  "CODE_VALUE_GITHUB_TOKEN", "CODE_VALUE_OPENAI_API_KEY",
                                  "GIT_DIR", "GIT_WORK_TREE", "GIT_INDEX_FILE"}},
                capture_output=True, timeout=90, stdin=subprocess.DEVNULL)
        except (OSError, subprocess.TimeoutExpired) as exc:
            raise ReviewError(f"无法运行 git {args[0]}，请检查安装或网络。") from exc
        if proc.returncode:
            if optional:
                return b""
            raise ReviewError(f"git {args[0]} 失败，请检查父仓库、网络及 GitHub 读取权限。")
        return proc.stdout

    def _api(self, number):
        path = f"https://api.github.com/repos/{self.repo}/pulls"
        headers = {"Accept": "application/vnd.github+json"}
        if self.token:
            headers["Authorization"] = "Bearer " + self.token
        if number:
            path += f"/{number}"
        rows = []
        page = 1
        while True:
            try:
                res = requests.get(path, headers=headers, timeout=(6, 20),
                                   params={} if number else {"state": "all", "per_page": 100, "page": page},
                                   allow_redirects=False)
                if res.status_code != 200:
                    raise ReviewError(f"GitHub REST 返回 HTTP {res.status_code}，请核对令牌的仓库访问和 PR 权限。")
                data = res.json()
                for p in ([data] if number else data):
                    rows.append(Pull(
                        int(p["number"]), p["title"], "已合并" if p["merged_at"]
                        else ("待合并" if p["state"] == "open" else "已关闭"),
                        check_sha(p["head"]["sha"]), check_sha(p["base"]["sha"]),
                        p["head"]["ref"], p["base"]["ref"], (p.get("user") or {}).get("login", ""),
                        check_sha(p["merge_commit_sha"]) if p["merged_at"] and p.get("merge_commit_sha") else ""))
                if number or "next" not in res.links:
                    break
                page += 1
            except (requests.RequestException, ValueError, KeyError, TypeError) as exc:
                raise ReviewError("GitHub REST 无法访问或返回内容不完整。") from exc
        return rows

    def ensure_commit(self, sha, ref=None):
        check_sha(sha)
        if not self.git("rev-parse", "--verify", f"{sha}^{{commit}}", optional=True):
            self.git("fetch", "--quiet", "--no-tags", "--no-write-fetch-head",
                     "--no-recurse-submodules", "--refmap=", "origin", ref or sha)
            if not self.git("rev-parse", "--verify", f"{sha}^{{commit}}", optional=True):
                raise ReviewError("云端分支可能已更新，请重新读取 PR。")

    def _refs(self, number):
        raw = self.git("ls-remote", "origin", "refs/heads/main", "refs/pull/*/head")
        refs = {ref: check_sha(sha) for sha, ref in
                (row.split("\t") for row in raw.decode().splitlines())}
        main = refs.get("refs/heads/main")
        if not main:
            raise ReviewError("未找到 origin 的 main 分支，请改用 GitHub REST。")
        self.ensure_commit(main, "refs/heads/main")
        merges = {}
        log = self.git("log", "--first-parent", "--merges", "--format=%H%x00%P%x00%s%x00%b%x00", main)
        fields = decode(log).split("\0")
        for i in range(0, len(fields) - 1, 4):
            sha, parents, subject, body = fields[i:i+4]
            match = re.match(r"Merge pull request #(\d+) from [^/]+/(.+)", subject)
            if match and len(parents.split()) == 2:
                base, head = parents.split()
                merges.setdefault((int(match[1]), head), (sha.strip(), base, match[2], body.strip()))
        rows = []
        for ref, head in refs.items():
            m = re.fullmatch(r"refs/pull/(\d+)/head", ref)
            if not m or (number and number != int(m[1])):
                continue
            n = int(m[1])
            merged, base, branch, body = merges.get((n, head), ("", main, "", ""))
            rows.append(Pull(n, body.splitlines()[0] if body else f"Pull request #{n}",
                             "已合并" if merged else "状态未核实", head, base, branch,
                             merged=merged, source="GitHub Git refs"))
        return rows

    def pulls(self, number=None):
        if self.source == "git":
            rows = self._refs(number)
        else:
            try:
                rows = self._api(number)
            except ReviewError as exc:
                if self.source == "api":
                    raise
                self.notice = f"{exc} 已改用 GitHub 的 Git 引用读取代码，部分 PR 信息可能缺失。"
                rows = self._refs(number)
        if not rows:
            raise ReviewError("未找到对应的 GitHub PR 记录。")
        return sorted(rows, key=lambda row: row.number, reverse=True)

    def comparison_base(self, pr):
        self.ensure_commit(pr.head, f"refs/pull/{pr.number}/head")
        target = pr.base
        if pr.merged:
            self.ensure_commit(pr.merged)
            parents = self.git("show", "-s", "--format=%P", pr.merged).decode().split()
            if len(parents) == 2 and parents[1] == pr.head:
                target = parents[0]
        self.ensure_commit(target)
        base = check_sha(self.git("merge-base", target, pr.head).decode().strip())
        if base == pr.head:
            raise ReviewError("无法可靠还原该 PR 的合并前基线，已停止，避免误报为没有改动。")
        return base

    def snapshot(self, pr):
        base = self.comparison_base(pr)
        fields = decode(self.git("log", "--reverse", "--format=%H%x00%an%x00%s%x00%aI%x00",
                                 f"{base}..{pr.head}")).split("\0")
        commits = [CommitMetadata(fields[i].strip(), *fields[i+1:i+4])
                   for i in range(0, len(fields)-1, 4)]
        out = Snapshot(self.repo, pr, base, commits)
        diff = ["diff", "--no-color", "--no-ext-diff", "--no-textconv", "--no-renames"]
        raw = self.git(*diff, "--raw", "--no-abbrev", "-z", base, pr.head, "--").split(b"\0")
        for i in range(0, len(raw)-1, 2):
            oldmode, mode, before, after, flag = raw[i].decode().lstrip(":").split()
            path = raw[i+1].decode("utf-8")
            if not is_cpp(path):
                out.excluded += 1
                continue
            problem = ""
            patch = ""
            if {oldmode, mode} - {"100644", "100755", "000000"}:
                problem = "非普通文件"
            elif any(int(self.git("cat-file", "-s", oid)) > 2_000_000
                     for oid in (before, after) if oid.strip("0")):
                problem = "单文件超过 2 MB"
            else:
                patch = decode(self.git(*diff, "-U3", base, pr.head, "--", path))
                if not re.search(r"^@@ ", patch, re.M):
                    problem = "二进制或没有文本改动"
            entry = DiffEntry(path, path, patch, {"A": "added", "D": "deleted"}.get(flag, "modified"),
                              new_file=flag == "A", deleted_file=flag == "D")
            out.changes.append(Change(entry, before, after, problem))
        return out

    def lines(self, change, side):
        oid = change.after if side == "new" else change.before
        if change.skipped or not oid.strip("0"):
            return []
        return decode(self.git("cat-file", "blob", check_sha(oid))).splitlines()
