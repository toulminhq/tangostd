from __future__ import annotations

from . import default_model
from .session_model import SessionModel


def _require_model() -> SessionModel:
    """init으로 정한 패키지 모델. init 전(또는 init(None) 뒤)이면 RuntimeError(Go requireModel)."""
    if default_model._default_model is None:
        raise RuntimeError("session: model not configured (call session.Init first)")
    return default_model._default_model
