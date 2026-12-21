from __future__ import annotations

from typing import Any

from tangine import Context, Specs

from .judge import _judge


def is_greater_than(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """tangdown "is greater than"(Go IsGreaterThan): 양쪽 "%v" 꼴을 float로 읽어 value > target이면 +1. 값이 없거나 읽지 못하면 -1."""
    return _judge(ctx, specs, "is greater than", "target", False)
