from __future__ import annotations

from typing import Any

from tangine import Context, Specs

from .judge import _judge


def is_not_in(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """tangdown not "is in"(Go IsNotIn): IsIn의 반대. 값이 없으면 +1."""
    return _judge(ctx, specs, "is in", "list", True)
