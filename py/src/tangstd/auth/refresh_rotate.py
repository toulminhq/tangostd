from __future__ import annotations

from tangine import Context, Specs, arg

from ._helpers import REFRESH_TYP, parse_token, plain_numbers, refresh_token_hash, sign_token
from .config import current_config


def refresh_rotate(ctx: Context, specs: Specs) -> None:
    """do: refresh-token을 검증(서명, 만료, typ = "refresh")하고 같은 클레임으로
    새 access·refresh 토큰을 서명한다. exp, jti, typ은 빼고 다시 서명한다.
    claims, old-hash, access-token, refresh-token, refresh-hash, expires-at을 쓴다.
    폐기 확인·저장은 호출하는 op가 model로 한다."""
    token = arg(ctx, specs, "refresh-token", str)
    try:
        claims = parse_token(token)
    except Exception as e:
        raise ValueError(f"auth: verify refresh token: {e}") from e
    if claims.get("typ") != REFRESH_TYP:
        raise ValueError("auth: access token used as refresh token")
    for k in ("exp", "jti", "typ"):
        claims.pop(k, None)

    cfg = current_config()
    try:
        access, _ = sign_token(cfg, cfg.access_ttl, "AccessTTL", claims)
    except Exception as e:
        raise ValueError(f"auth: issue access token: {e}") from e
    try:
        refresh, exp = sign_token(cfg, cfg.refresh_ttl, "RefreshTTL", claims)
    except Exception as e:
        raise ValueError(f"auth: issue refresh token: {e}") from e

    specs.set(ctx, "claims", plain_numbers(claims))
    specs.set(ctx, "old-hash", refresh_token_hash(token))
    specs.set(ctx, "access-token", access)
    specs.set(ctx, "refresh-token", refresh)
    specs.set(ctx, "refresh-hash", refresh_token_hash(refresh))
    specs.set(ctx, "expires-at", exp)
