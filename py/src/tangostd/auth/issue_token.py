from __future__ import annotations

from toulmin import Context, Specs

from ._helpers import sign_token
from .config import current_config


def issue_token(ctx: Context, specs: Specs) -> None:
    """do: claims(선택)에 exp = 지금 + access_ttl을 더해 HS256 access 토큰을
    서명하고 access-token, expires-at(datetime, UTC)을 쓴다."""
    claims, _ = specs.get(ctx, "claims")
    cfg = current_config()
    token, exp = sign_token(cfg, cfg.access_ttl, "AccessTTL", claims)
    specs.set(ctx, "access-token", token)
    specs.set(ctx, "expires-at", exp)
