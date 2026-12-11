from __future__ import annotations

from typing import Any

from toulmin import Context, Specs

from .judge import _judge


def is_not_less_than(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """IsLessThan의 반대(Go IsNotLessThan). 값이 없거나 읽지 못하면 +1."""
    return _judge(ctx, specs, "is less than", "target", True)
