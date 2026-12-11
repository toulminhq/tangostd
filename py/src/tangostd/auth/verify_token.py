from __future__ import annotations

from toulmin import Context, Specs, arg

from ._helpers import REFRESH_TYP, parse_token, plain_numbers


def verify_token(ctx: Context, specs: Specs) -> None:
    """do: token을 HS256·만료 전 JWT로 검증하고 클레임을 claims에 쓴다.
    refresh 토큰(typ = "refresh"), exp 없는 토큰, 다른 alg는 오류."""
    token = arg(ctx, specs, "token", str)
    claims = parse_token(token)
    if claims.get("typ") == REFRESH_TYP:
        raise ValueError("auth: refresh token used as access token")
    specs.set(ctx, "claims", plain_numbers(claims))
