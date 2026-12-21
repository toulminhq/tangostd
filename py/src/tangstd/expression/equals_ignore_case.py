from __future__ import annotations

from typing import Any

from tangine import Context, Specs

from .judge import _judge


def equals_ignore_case(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """Equals를 대소문자 접기로(Go EqualsIgnoreCase). 공백은 깎지 않는다. 값이 없으면 -1, 없는 target은 None."""
    return _judge(ctx, specs, "equals ignoring case", "target", False)
