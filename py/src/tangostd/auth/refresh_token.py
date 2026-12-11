from __future__ import annotations

from toulmin import Context, Specs

from ._helpers import refresh_token_hash, sign_token
from .config import current_config


def refresh_token(ctx: Context, specs: Specs) -> None:
    """do: refresh_ttl로 서명한 refresh 토큰. refresh-token, expires-at, hash를 쓴다."""
    claims, _ = specs.get(ctx, "claims")
    cfg = current_config()
    token, exp = sign_token(cfg, cfg.refresh_ttl, "RefreshTTL", claims)
    specs.set(ctx, "refresh-token", token)
    specs.set(ctx, "expires-at", exp)
    specs.set(ctx, "hash", refresh_token_hash(token))
