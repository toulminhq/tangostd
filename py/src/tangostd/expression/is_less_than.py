from __future__ import annotations

from typing import Any

from toulmin import Context, Specs

from .judge import _judge


def is_less_than(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """tango "is less than"(Go IsLessThan): value < target이면 +1. 값이 없거나 읽지 못하면 -1."""
    return _judge(ctx, specs, "is less than", "target", False)
