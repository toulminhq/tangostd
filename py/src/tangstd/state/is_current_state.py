from __future__ import annotations

from typing import Any

from tangine import Context, Specs

from .scalar_arg import _scalar_arg


def is_current_state(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """current-state가 from과 값으로 같으면 +1, 아니면 -1(Go IsCurrentState). 상태는 문자열·수이고
    IsOwner의 ID처럼 비교한다(2 = "2"). 입력이 없거나 문자열·수가 아니면 -1과 그 예외를 근거로,
    None·빈 상태는 -1, 근거 None."""
    try:
        from_ = _scalar_arg(ctx, specs, "from")
        current = _scalar_arg(ctx, specs, "current-state")
    except (ValueError, TypeError) as e:
        return -1.0, e
    if current == "" or current != from_:
        return -1.0, None
    return 1.0, None
