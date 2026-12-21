from __future__ import annotations

from .cache_model import CacheModel

_default_model: CacheModel | None = None


def init(model: CacheModel | None) -> None:
    """set·get·delete do가 쓰는 패키지 CacheModel을 정한다(Go Init)."""
    global _default_model
    _default_model = model
