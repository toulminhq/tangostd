from __future__ import annotations

from typing import Protocol, runtime_checkable


@runtime_checkable
class RateLimiter(Protocol):
    """요청 제한 판단(Go RateLimiter)."""

    def is_limited(self, key: str) -> bool: ...
