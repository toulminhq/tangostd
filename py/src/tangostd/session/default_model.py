from __future__ import annotations

from .session_model import SessionModel

_default_model: SessionModel | None = None


def init(model: SessionModel | None) -> None:
    """set·get·delete do가 쓰는 패키지 SessionModel을 정한다(Go Init)."""
    global _default_model
    _default_model = model
