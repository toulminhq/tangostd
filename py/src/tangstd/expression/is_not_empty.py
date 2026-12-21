from __future__ import annotations

from typing import Any

from tangine import Context, Specs

from .judge import _judge


def is_not_empty(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """tangdown "is not empty"(Go IsNotEmpty): value가 있고 None이 아니며 비지 않았으면 +1, 아니면 -1."""
    return _judge(ctx, specs, "is not empty", "", False)
