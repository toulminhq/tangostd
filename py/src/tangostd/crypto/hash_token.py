from __future__ import annotations

import hashlib

from toulmin import Context, Specs, arg


def hash_token(ctx: Context, specs: Specs) -> None:
    """token의 SHA-256을 소문자 hex 64자로 hash에 쓰는 do(Go HashToken)."""
    token = arg(ctx, specs, "token", str)
    specs.set(ctx, "hash", hashlib.sha256(token.encode()).hexdigest())
