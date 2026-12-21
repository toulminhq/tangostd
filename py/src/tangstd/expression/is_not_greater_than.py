from __future__ import annotations

from typing import Any

from tangine import Context, Specs

from .judge import _judge


def is_not_greater_than(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """IsGreaterThan의 반대(Go IsNotGreaterThan). 값이 없거나 읽지 못하면 +1."""
    return _judge(ctx, specs, "is greater than", "target", True)
