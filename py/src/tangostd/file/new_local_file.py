from __future__ import annotations

from .file_model import FileModel
from .local_file import _LocalFile


def new_local_file(root: str) -> FileModel:
    """로컬 파일 시스템을 쓰는 FileModel을 만든다(Go NewLocalFile)."""
    return _LocalFile(root)
