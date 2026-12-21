from __future__ import annotations

from typing import Any

from tangine import Context, Specs

from .decide import _decide


def is_not_true(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """tangdown 부정 맨 불 조건(Go IsNotTrue): value의 "%v" 꼴이 정확히 "true"가 아니면 +1. 값이 없으면 +1."""
    lhs, ok = specs.get(ctx, "value")
    return _decide("equals", lhs, ok, "true", True, True)
