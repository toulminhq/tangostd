from __future__ import annotations

from typing import Any

from .numbers import _numbers
from .numeric_op import _numeric_op


def _compare_numeric(op: str, lhs: Any, rhs: Any) -> bool:
    """"%v" 꼴을 float로 읽어 비교한다. 읽지 못하거나 NaN·무한이면 False(Go compareNumeric)."""
    fv, tv, ok = _numbers(lhs, rhs)
    if not ok:
        return False
    return _numeric_op(op, fv, tv)
