"""Commit and file change data used by the review package."""

from dataclasses import dataclass


@dataclass(frozen=True, slots=True)
class CommitMetadata:
    """commit 元数据。"""

    commit_id: str
    author_name: str
    commit_title: str
    commit_time: str
    parent_commit_id: str | None = None


@dataclass(frozen=True, slots=True)
class DiffEntry:
    """单个文件 diff。"""

    old_path: str
    new_path: str
    diff: str
    change_kind: str = "modified"
    new_file: bool = False
    deleted_file: bool = False
    renamed_file: bool = False

    @property
    def file_path(self) -> str:
        """返回报告用文件路径。"""

        return self.new_path or self.old_path
