from __future__ import annotations

from typing import Any

from toulmin import Context, Specs

from .scalar import _is_nil_value, _scalar_arg


def is_owner(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsOwner): user가 있고 user-id가 resource-owner와 값으로 같으면 +1.
    ID는 문자열·수(5 = "5", "05"·"5.0"은 5가 아님). user가 없거나 None이면 -1(근거 None).
    user-id·resource-owner가 없거나 문자열·수가 아니면 -1과 입력 오류. 빈 ID는 -1.
    OwnerSpec은 기준이 없으므로 받기만 하고 읽지 않는다."""
    user, _ = specs.get(ctx, "user")
    if _is_nil_value(user):
        return -1, None
    try:
        user_id = _scalar_arg(ctx, specs, "user-id")
        owner = _scalar_arg(ctx, specs, "resource-owner")
    except (ValueError, TypeError) as e:
        return -1, e
    if user_id == "" or user_id != owner:
        return -1, None
    return 1, None
