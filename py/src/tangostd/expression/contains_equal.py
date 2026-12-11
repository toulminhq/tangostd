from __future__ import annotations

from typing import Any


def _contains_equal(lhs: Any, items: Any) -> bool:
    """lhs가 Equals 규칙("%v" 꼴 비교, None은 아무것과도 같지 않음)으로 items 중 하나와
    같은지(Go containsEqual)."""
    from .compare import _compare
    return any(_compare("equals", lhs, True, item) for item in (items or []))
