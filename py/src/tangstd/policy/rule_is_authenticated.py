from __future__ import annotations

from typing import Any

from tangine import Context, Specs

from .scalar import _is_nil_value


def is_authenticated(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsAuthenticated): 입력 user가 있고 None이 아니면 +1, 아니면 -1(근거 None)."""
    user, _ = specs.get(ctx, "user")
    if _is_nil_value(user):
        return -1, None
    return 1, None
