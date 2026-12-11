from __future__ import annotations

from typing import Any

from toulmin import Context, Specs

from .judge import _judge


def not_equals_ignore_case(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """EqualsIgnoreCase의 반대(Go NotEqualsIgnoreCase). 값이 없으면 +1."""
    return _judge(ctx, specs, "equals ignoring case", "target", True)
