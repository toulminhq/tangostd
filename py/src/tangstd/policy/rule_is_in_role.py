from __future__ import annotations

from typing import Any

from tangine import Context, Specs

from .scalar import _is_nil_value, _scalar_arg
from .specs import RoleSpec


def is_in_role(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsInRole): user가 있고 user-role이 요구 역할과 값으로 같으면 +1.
    요구 역할은 입력 role 또는 RoleSpec(우선). 역할은 문자열·수(2 = "2").
    user가 없거나 None이면 -1(근거 None). user-role·role이 없거나 문자열·수가
    아니면 -1과 입력 오류. 빈 역할은 -1."""
    user, _ = specs.get(ctx, "user")
    if _is_nil_value(user):
        return -1, None
    try:
        user_role = _scalar_arg(ctx, specs, "user-role")
        rs = specs.find("RoleSpec")
        want = rs.role if isinstance(rs, RoleSpec) else _scalar_arg(ctx, specs, "role")
    except (ValueError, TypeError) as e:
        return -1, e
    if user_role == "" or user_role != want:
        return -1, None
    return 1, None
