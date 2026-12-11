from __future__ import annotations

import hashlib

from toulmin import Context, Specs

from . import _helpers


def new_opaque_token(ctx: Context, specs: Specs) -> None:
    """do: 32 랜덤 바이트 hex(64자)를 token에, 그 SHA-256 hex를 hash에 쓴다."""
    token = _helpers.random_bytes(32).hex()
    specs.set(ctx, "token", token)
    specs.set(ctx, "hash", hashlib.sha256(token.encode()).hexdigest())
