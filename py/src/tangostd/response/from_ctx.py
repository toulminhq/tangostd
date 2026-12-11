from __future__ import annotations

from toulmin import Context

from .ctx_key import CTX_KEY
from .value import Value


def from_ctx(ctx: Context) -> tuple[Value, bool]:
    """ctx["response"]의 Value(Go From). response do가 돌지 않았거나 다른 값이
    있으면 (빈 Value, False). (from은 파이썬 예약어라 이름을 from_ctx로 한다.)"""
    v = ctx.get(CTX_KEY)
    if isinstance(v, Value):
        return v, True
    return Value(), False
