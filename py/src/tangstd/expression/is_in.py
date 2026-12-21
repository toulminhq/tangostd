from __future__ import annotations

from typing import Any

from tangine import Context, Specs

from .judge import _judge


def is_in(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """tangdown "is in"(Go IsIn): value가 있고 list의 원소면 +1. list는 list·tuple(원소를 Equals 규칙으로 비교), string_list()가 있는 것(StringListSpec; 정확히 비교), 그 밖에는 "%v" 꼴의 쉼표 목록(항목 공백 제거). 값이 없으면 -1."""
    return _judge(ctx, specs, "is in", "list", False)
