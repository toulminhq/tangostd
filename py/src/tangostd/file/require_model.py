from __future__ import annotations

from . import default_model
from .file_model import FileModel


def _require_model() -> FileModel:
    """init으로 정한 패키지 모델. init 전(또는 init(None) 뒤)에는 오류를 던진다."""
    if default_model._default_model is None:
        raise RuntimeError("file: model not configured (call file.Init first)")
    return default_model._default_model
