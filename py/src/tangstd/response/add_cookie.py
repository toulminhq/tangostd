from __future__ import annotations

import dataclasses
from http.cookies import Morsel

from tangine import Context

from .ctx_key import CTX_KEY
from .from_ctx import from_ctx


def _add_cookie(ctx: Context, c: Morsel) -> None:
    """c를 지금 Value의 cookies에 더한다(복사해서, 앞서 읽은 Value는 그대로)."""
    cur, _ = from_ctx(ctx)
    ctx.set(CTX_KEY, dataclasses.replace(cur, cookies=list(cur.cookies or []) + [c]))
