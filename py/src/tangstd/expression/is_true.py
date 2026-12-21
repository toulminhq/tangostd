from __future__ import annotations

from typing import Any

from tangine import Context, Specs

from .decide import _decide


def is_true(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """tangdown 맨 불 조건(Go IsTrue; `x` equals "true"): value의 "%v" 꼴이 정확히 "true"(True 또는 "true")면 +1, 아니면 -1. 값이 없으면 -1."""
    lhs, ok = specs.get(ctx, "value")
    return _decide("equals", lhs, ok, "true", True, False)
