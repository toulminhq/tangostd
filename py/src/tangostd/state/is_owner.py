from __future__ import annotations

from typing import Any

from toulmin import Context, Specs

from .scalar_arg import _scalar_arg


def is_owner(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """user-id가 resource-owner-id와 값으로 같으면 +1, 아니면 -1(Go IsOwner). ID는 문자열·수:
    5와 "5"는 같고 "05"·"5.0"은 5가 아니다. 입력이 없거나 문자열·수가 아니면 -1과 그 예외를 근거로,
    None·빈 ID는 -1, 근거 None. OwnerSpec은 기준이 없어 받기만 하고 읽지 않는다."""
    try:
        user_id = _scalar_arg(ctx, specs, "user-id")
        owner = _scalar_arg(ctx, specs, "resource-owner-id")
    except (ValueError, TypeError) as e:
        return -1.0, e
    if user_id == "" or user_id != owner:
        return -1.0, None
    return 1.0, None
