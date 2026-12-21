from __future__ import annotations

from typing import Any

from tangine import Context, Specs

from .judge import _judge


def is_at_least(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """tangdown "is at least"(Go IsAtLeast): value >= target이면 +1. 값이 없거나 읽지 못하면 -1."""
    return _judge(ctx, specs, "is at least", "target", False)
