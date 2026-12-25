"""Run with python -m unittest discover -s tests. No real repository or API key needed."""
import json
import subprocess
import tempfile
import threading
import unittest
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
from unittest.mock import Mock, patch

from github_review.models import DiffEntry
from github_review.agent import Agent, diff_rows
from github_review.cli import model_client
from github_review.github import Change, GitHub, Pull, ReviewError, Snapshot, is_cpp
from github_review.report import render

BASE, HEAD, MERGE = "1"*40, "2"*40, "3"*40
PATCH = "@@ -10,2 +10,2 @@\n before\n-old\n+new <tag>\n"
EMPTY = '{"action":"finish","issues":[]}'


def sample(diff=PATCH):
    change = Change(DiffEntry("a.h", "a.h", diff), BASE, HEAD)
    return Snapshot("org/test", Pull(3, "<script>alert(1)</script>", "已合并", HEAD, BASE), BASE, [], [change])


def finish(line=11, side="new"):
    return json.dumps({"action": "finish", "issues": [{
        "severity": "medium", "line": line, "side": side, "title": "<title>",
        "impact": "bad", "suggestion": "fix"
    }]})


class GithubTests(unittest.TestCase):
    def test_suffix(self):
        self.assertTrue(all(is_cpp("a." + ext) for ext in ["cpp", "H", "HPP"]))
        self.assertFalse(any(is_cpp("a." + ext) for ext in ["c", "cc", "ui", "hxx", "cpp.md", "pri"]))

    def test_github_api_pages(self):
        def page(n, next_page):
            r = Mock(status_code=200, links={"next": {}} if next_page else {})
            r.json.return_value = [{"number": n, "title": "test", "state": "closed",
                                    "merged_at": "now", "merge_commit_sha": MERGE,
                                    "user": {"login": "user"}, "base": {"sha": BASE, "ref": "main"},
                                    "head": {"sha": HEAD, "ref": "work"}}]
            return r
        with patch.object(GitHub, "git", return_value=b"https://github.com/org/project.git"), \
             patch("github_review.github.requests.get", side_effect=[page(1, True), page(2, False)]) as req:
            gh = GitHub(Path("."), "dummy", "api")
            rows = gh.pulls()
            self.assertEqual([r.number for r in rows], [2, 1])
            self.assertEqual(rows[0].author, "user")
            self.assertEqual(req.call_args.kwargs["params"]["page"], 2)
            self.assertEqual(req.call_args.kwargs["params"]["state"], "all")
            self.assertFalse(req.call_args.kwargs["allow_redirects"])

    def test_api_failure_fallback_and_state(self):
        def git(cmd, *args, **kwargs):
            if cmd == "remote":
                return b"git@github.com:owner/repo.git"
            if cmd == "ls-remote":
                return f"{MERGE}\trefs/heads/main\n{HEAD}\trefs/pull/3/head\n{BASE}\trefs/pull/4/head\n".encode()
            if cmd == "log":
                return f"{MERGE}\0{BASE} {HEAD}\0Merge pull request #3 from owner/new\0title\0".encode()
            return MERGE.encode()
        with patch.object(GitHub, "git", side_effect=git), \
             patch("github_review.github.requests.get", return_value=Mock(status_code=404)):
            gh = GitHub(Path("."))
            rows = gh.pulls()
            self.assertEqual([p.state for p in rows], ["状态未核实", "已合并"])
            self.assertEqual(rows[1].branch, "new")
            self.assertEqual(rows[1].base, BASE)
            self.assertIn("404", gh.notice)
            gh.source = "api"
            with self.assertRaises(ReviewError):
                gh.pulls(3)

    def test_real_git_snapshot_ignores_worktree(self):
        with tempfile.TemporaryDirectory() as d:
            path = Path(d)
            def git(*args):
                return subprocess.check_output(["git", "-C", d, "-c", "user.name=QA",
                                                "-c", "user.email=qa@example.com",
                                                "-c", "commit.gpgsign=false", *args],
                                               stderr=subprocess.PIPE).decode().strip()
            git("init", "-b", "main")
            git("remote", "add", "origin", "https://github.com/org/repo.git")
            (path / "old.h").write_text("int old;\n")
            git("add", "old.h")
            git("commit", "-m", "base")
            base = git("rev-parse", "HEAD")
            git("switch", "-c", "work")
            git("rm", "old.h")
            for name in ("a.hpp", "b.cpp", "file.ui"):
                (path / name).write_text("int value;\n")
                git("add", name)
            git("commit", "-m", "test review")
            head = git("rev-parse", "HEAD")
            git("switch", "main")
            git("merge", "--no-ff", "work", "-m", "Merge pull request #1 from org/work")
            merge = git("rev-parse", "HEAD")
            (path / "a.hpp").write_text("not part of PR")
            github = GitHub(path)
            s = github.snapshot(Pull(1, "test", "已合并", head, merge, merged=merge))
            self.assertEqual(s.base, base)
            self.assertEqual(len(s.commits), 1)
            self.assertEqual(s.excluded, 1)
            self.assertEqual(len(s.changes), 3)
            self.assertEqual(github.lines(s.changes[0], "new"), ["int value;"])
            self.assertTrue(s.changes[-1].entry.deleted_file)
            self.assertEqual(git("branch", "--show-current"), "main")
            self.assertEqual((path / "a.hpp").read_text(), "not part of PR")


class AgentTests(unittest.TestCase):
    def setUp(self):
        self.gh = Mock()
        self.gh.lines.return_value = ["alpha", "beta"]
        self.agent = Agent(self.gh, sample())

    def test_hunks(self):
        rows = list(diff_rows(PATCH + "@@ -29,0 +30 @@\n+++i;\n\\ No newline at end of file\n"))
        self.assertEqual(rows[1:3], [("-", 11, "old"), ("+", 11, "new <tag>")])
        self.assertEqual(rows[-1], ("+", 30, "++i;"))

    def test_react_repair_and_html(self):
        chat = Mock(side_effect=['{"action":"search","text":"alpha"}',
                                 '{"action":"read_context","file":1,"start":2,"end":2}',
                                 finish(900), finish()])
        r = self.agent.run(chat)
        self.assertEqual(r.status, "审查完成")
        self.assertEqual(len(r.issues), 1)
        self.assertEqual(r.issues[0].evidence, "new <tag>")
        self.assertIn("beta", str(chat.call_args))
        page = render(self.agent.snapshot, r)
        self.assertNotIn("<script>alert(1)", page)
        self.assertIn("&lt;tag&gt;", page)
        self.assertIn('href="#f1-new-11"', page)
        self.assertIn('id="f1-new-11"', page)

    def test_invalid_actions_bounded(self):
        chat = Mock(side_effect=["garbage", '{"action":"shell"}',
                                 '{"action":"read_context","file":0,"start":1,"end":2}', finish(10)])
        r = self.agent.run(chat, max_steps=4)
        self.assertEqual(r.status, "审查未完成")
        self.assertEqual(chat.call_count, 4)
        self.gh.lines.assert_not_called()

    def test_no_config_error_and_no_files(self):
        self.assertEqual(self.agent.run().status, "待配置模型")
        self.assertEqual(self.agent.run(disabled="未启用模型").status, "未启用模型")
        failure = Mock(side_effect=RuntimeError("private backend text"))
        result = self.agent.run(failure)
        self.assertEqual(result.status, "审查未完成")
        self.assertNotIn("private backend text", render(self.agent.snapshot, result))
        s = sample()
        s.changes.clear()
        self.assertEqual(Agent(self.gh, s).run(failure).status, "无适用文件")
        self.assertEqual(failure.call_count, 1)

    def test_old_line_and_budget(self):
        r = self.agent.run(lambda _: finish(side="old"))
        self.assertEqual(r.issues[0].evidence, "old")
        a = Agent(self.gh, sample("@@ -0,0 +1,500 @@\n" + "+int longVariableName;\n"*500))
        self.assertGreater(len(a.parts), 1)
        self.assertEqual(sum(len(p.anchors) for p in a.parts), 500)
        r = a.run(lambda _: EMPTY, max_calls=1)
        self.assertEqual((r.status, r.done), ("部分完成", 1))

    def test_no_silent_skip(self):
        s = sample("@@ -0,0 +1 @@\n+" + "x"*8000 + "\n")
        r = Agent(self.gh, s).run(Mock())
        self.assertEqual(r.status, "没有可审查的文本")
        self.assertIn("过长", render(s, r))

    def test_sdk_against_loopback(self):
        requests = []
        class Handler(BaseHTTPRequestHandler):
            def do_POST(self):
                body = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
                requests.append((self.path, body))
                text = '{"action":"search","text":"alpha"}' if len(requests) == 1 else finish()
                response = json.dumps({"id": "test", "object": "chat.completion", "created": 1, "model": "local",
                                       "choices": [{"index": 0, "finish_reason": "stop",
                                                    "message": {"role": "assistant", "content": text}}]}).encode()
                self.send_response(200)
                self.send_header("Content-Type", "application/json")
                self.end_headers()
                self.wfile.write(response)

            def log_message(self, *args):
                pass

        with HTTPServer(("127.0.0.1", 0), Handler) as server:
            thread = threading.Thread(target=server.serve_forever, daemon=True)
            thread.start()
            try:
                client = model_client({"OPENAI_BASE_URL": f"http://127.0.0.1:{server.server_port}/v1",
                                       "OPENAI_API_KEY": "dummy", "OPENAI_MODEL": "local"})
                result = self.agent.run(client)
            finally:
                server.shutdown()
                thread.join()
        self.assertEqual(result.status, "审查完成")
        self.assertEqual(len(requests), 2)
        self.assertEqual(requests[0][0], "/v1/chat/completions")
        self.assertEqual(requests[0][1]["thinking"], {"type": "disabled"})
        self.assertIn("alpha", str(requests[1][1]["messages"][-1]))
        self.assertEqual(len(result.issues), 1)


if __name__ == "__main__":
    unittest.main()
