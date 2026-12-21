from __future__ import annotations

from tangine import Context, Specs, arg

from ._helpers import refresh_token_hash


def hash_refresh_token(ctx: Context, specs: Specs) -> None:
    """do: token의 sha256 hex를 hash에 쓴다(저장소는 건드리지 않는다)."""
    token = arg(ctx, specs, "token", str)
    specs.set(ctx, "hash", refresh_token_hash(token))
