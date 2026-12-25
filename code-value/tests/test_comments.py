"""Offline tests for comment publishing. No production writes."""
import io
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path
from unittest.mock import Mock, patch

from github_review.models import DiffEntry
from github_review.agent import Finding, Result
from github_review.cli import main
from github_review.comments import MARKER, MAX_BYTES, summary, publish
from github_review.github import Change, GitHub, Pull, ReviewError, Snapshot


def response(data, status=200, more=False):
    return Mock(status_code=status, links={"next": {}} if more else {}, json=Mock(return_value=data))


def comment(body, uid=11, cid=88):
    return {"id": cid, "body": body, "user": {"id": uid}}


class TestComments(unittest.TestCase):
    def setUp(self):
        self.gh = Mock(spec=GitHub)
        self.gh.notice = ""
        self.gh.token = "dummy-credential"
        self.gh.repo = "group/repo"
        self.pr = Pull(5, "hidden PR title", "待合并", "f"*40, "a"*40)
        self.gh._api.return_value = [self.pr]
        self.gh.pulls.return_value = [self.pr]
        self.gh.comparison_base.return_value = self.pr.base
        entry = DiffEntry("a b.cpp", "a b.cpp", "@@ -6 +6 @@\n-hidden-old\n+hidden-new\n")
        self.snap = Snapshot(self.gh.repo, self.pr, self.pr.base, [], [Change(entry, "", "")], 2)
        self.gh.snapshot.return_value = self.snap
        issue = Finding(1, "new", 6, "medium", "测试", "影响", "建议内容", "hidden-new")
        self.result = Result("审查完成", "hidden-model", 1, 1, [issue], ["hidden-events"])
        self.body = summary(self.snap, self.result)
        self.user = response({"id": 11})
        req = patch("github_review.comments.requests.request")
        self.request = req.start()
        self.addCleanup(req.stop)

    def test_markdown(self):
        self.assertIn("a%20b.cpp#L6", self.body)
        self.assertIn("+1 / −1", self.body)
        self.assertNotIn("hidden", self.body)
        issue = self.result.issues[0]
        issue.side = "old"
        issue.title = "@alice\n![a](https://example.org) <!-- fake -->"
        body = summary(self.snap, self.result)
        self.assertIn("/blob/" + self.pr.base + "/", body)
        self.assertNotIn("@alice", body)
        self.assertNotIn("https://example.org", body)
        self.assertNotIn("<!-- fake", body)
        self.result.issues *= 800
        body = summary(self.snap, self.result)
        self.assertLess(len(body.encode()), MAX_BYTES)
        self.assertIn("篇幅有限", body)

    def test_create_only_our_own_comment(self):
        self.request.side_effect = [self.user, response([comment(MARKER + "\nother", uid=56), comment("human")]),
                                    response(comment(self.body), 201)]
        self.assertIn("issuecomment-88", publish(self.gh, self.snap, self.body))
        method, url = self.request.call_args.args
        self.assertEqual((method, url), ("POST", "https://api.github.com/repos/group/repo/issues/5/comments"))
        self.assertEqual(self.request.call_args.kwargs["json"], {"body": self.body})
        self.assertFalse(self.request.call_args.kwargs["allow_redirects"])

    def test_update_across_pages(self):
        self.request.side_effect = [self.user, response([], more=True), response([comment(MARKER + "\nold")]),
                                    response(comment(self.body))]
        self.assertIn("已更新", publish(self.gh, self.snap, self.body))
        self.assertEqual(self.request.call_args_list[2].kwargs["params"]["page"], 2)
        self.assertEqual(self.request.call_args.args,
                         ("PATCH", "https://api.github.com/repos/group/repo/issues/comments/88"))

    def test_unchanged_is_read_only(self):
        self.request.side_effect = [self.user, response([comment(self.body.replace("\n", "\r\n"))])]
        self.assertIn("内容未变化", publish(self.gh, self.snap, self.body))
        self.assertEqual(self.request.call_count, 2)
        self.assertTrue(all(c.args[0] == "GET" for c in self.request.call_args_list))

    def test_stale_or_ambiguous_no_write(self):
        self.request.side_effect = [self.user, response([]), self.user, response([]), self.user,
                                    response([comment(self.body), comment(self.body, cid=77)])]
        self.gh._api.return_value = [Pull(5, "", "", "b"*40, "a"*40)]
        with self.assertRaises(ReviewError):
            publish(self.gh, self.snap, self.body)
        self.gh._api.return_value = [self.pr]
        self.gh.comparison_base.return_value = "c"*40
        with self.assertRaises(ReviewError):
            publish(self.gh, self.snap, self.body)
        self.gh.comparison_base.return_value = self.pr.base
        with self.assertRaises(ReviewError):
            publish(self.gh, self.snap, self.body)
        self.assertTrue(all(c.args[0] == "GET" for c in self.request.call_args_list))

    def test_incomplete_or_private_cannot_be_sent(self):
        self.result.done = 0
        with self.assertRaises(ReviewError):
            summary(self.snap, self.result)
        for body in [self.body + self.gh.token, self.body + "file:///test.html", self.body + "a-local-key",
                     self.body.replace(self.pr.head, "a"*40), self.body.replace("pull/5", "pull/8")]:
            with self.assertRaises(ReviewError):
                publish(self.gh, self.snap, body, secrets=("a-local-key",))
        self.request.assert_not_called()

    def test_write_error_no_second_write(self):
        self.request.side_effect = [self.user, response([]), response({"message": "sensitive"}, 403)]
        with self.assertRaisesRegex(ReviewError, "403") as error:
            publish(self.gh, self.snap, self.body)
        self.assertNotIn("sensitive", str(error.exception))
        self.assertEqual(self.request.call_count, 3)

    def test_cli_publish_and_reuse_without_model(self):
        cfg = {"GITHUB_TOKEN": self.gh.token, "OPENAI_API_KEY": "dummy-model-key",
               "OPENAI_MODEL": "test", "OPENAI_BASE_URL": "http://localhost/v1", "GITHUB_COMMENT": "1"}
        with tempfile.TemporaryDirectory() as tmp, patch("github_review.cli.ROOT", Path(tmp)), \
                patch("github_review.cli.GitHub", return_value=self.gh), \
                patch("github_review.cli.settings", return_value=cfg), \
                patch("github_review.cli.model_client", return_value=Mock(return_value='{"action":"finish","issues":[]}')) as client, \
                redirect_stdout(io.StringIO()):
            self.request.side_effect = [self.user, response([], 404)]
            self.assertEqual(main(["--pr", "5"]), 3)
            path = Path(tmp)/"reports"/"PR-5-ffffffff-comment.md"
            self.assertTrue(path.with_name("PR-5-ffffffff-review.html").is_file())
            draft = path.read_text(encoding="utf-8").strip()
            self.request.side_effect = [self.user, response([]), response(comment(draft), 201)]
            self.assertEqual(main(["--pr", "5", "--publish-only"]), 0)
            self.assertEqual(client.call_count, 1)
            self.request.reset_mock()
            self.assertEqual(main(["--pr", "5", "--no-ai"]), 0)
            self.assertEqual(main(["--pr", "5", "--no-comment"]), 0)
            self.assertEqual(main(["--list"]), 0)
            self.request.assert_not_called()


if __name__ == "__main__":
    unittest.main()
