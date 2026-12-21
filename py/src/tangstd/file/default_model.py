from __future__ import annotations

from .file_model import FileModel

_default_model: FileModel | None = None


def init(model: FileModel | None) -> None:
    """upload, download, delete do가 쓸 패키지 FileModel을 정한다(Go Init).
    애플리케이션 시작 때 한 번 부른다."""
    global _default_model
    _default_model = model
