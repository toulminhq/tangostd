from __future__ import annotations

from typing import Any

from tangine import Context, Specs

from .judge import _judge


def equals(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """tangdown "equals"(Go Equals): value가 있고 "%v" 꼴이 target과 같으면 +1(int 5는 "5"와 같다), 아니면 -1. 없는 target은 None."""
    return _judge(ctx, specs, "equals", "target", False)
