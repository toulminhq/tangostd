from __future__ import annotations

from typing import Any

from tangine import Context, Specs

from .judge import _judge


def not_equals(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """tangdown not "equals"(Go NotEquals): Equals의 반대. 값이 없으면 +1."""
    return _judge(ctx, specs, "equals", "target", True)
