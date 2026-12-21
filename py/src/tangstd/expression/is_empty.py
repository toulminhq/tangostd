from __future__ import annotations

from typing import Any

from tangine import Context, Specs

from .judge import _judge


def is_empty(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """tangdown "is empty"(Go IsEmpty): value가 없거나 None이거나 "%v" 꼴이 ""(또는 빈 list·dict)면 +1, 아니면 -1."""
    return _judge(ctx, specs, "is empty", "", False)
