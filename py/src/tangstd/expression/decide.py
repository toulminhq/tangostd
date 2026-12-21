from __future__ import annotations

from typing import Any

from tangine import Fact

from .compare import _compare
from .format_v import _format_v


def _decide(op: str, lhs: Any, ok: bool, rhs: Any, has_rhs: bool, negate: bool) -> tuple[float, Any]:
    """op를 적용하고 negate면 뒤집어 +1/-1과 Fact(tangdown Compare 증인 꼴)를 돌려준다(Go decide).
    where는 "value", expected는 "<op>" 또는 "<op> <rhs>", actual은 lhs(값이 없으면 None)."""
    b = _compare(op, lhs, ok, rhs) != negate
    expected = op + " " + _format_v(rhs) if has_rhs else op
    fact = Fact(where="value", expected=expected, actual=lhs if ok else None)
    return (1.0 if b else -1.0), fact
