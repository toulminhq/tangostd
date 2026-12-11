from __future__ import annotations

from typing import Any

from toulmin import Context, Specs, arg, opt_arg

from .rate_limiter import RateLimiter


def is_rate_limited(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsRateLimited): rate-limiter가 client-ip를 제한하면 +1, 아니면 -1.
    rate-limiter는 선택(없거나 None이면 -1, 근거 None). client-ip는 필수.
    입력이 없거나 형이 틀리면 -1과 입력 오류."""
    try:
        limiter = opt_arg(ctx, specs, "rate-limiter", RateLimiter)
        if limiter is None:
            return -1, None
        client_ip = arg(ctx, specs, "client-ip", str)
    except (ValueError, TypeError) as e:
        return -1, e
    if not limiter.is_limited(client_ip):
        return -1, None
    return 1, None
