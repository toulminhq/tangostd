from __future__ import annotations

from tangine import Context

from .ctx_key import CTX_KEY
from .from_ctx import from_ctx
from .value import Value


def _set_kind(ctx: Context, nxt: Value) -> None:
    """nxt를 응답으로 두되 지금의 headers와 cookies를 이어 받는다."""
    cur, _ = from_ctx(ctx)
    nxt.headers = cur.headers
    nxt.cookies = cur.cookies
    ctx.set(CTX_KEY, nxt)
