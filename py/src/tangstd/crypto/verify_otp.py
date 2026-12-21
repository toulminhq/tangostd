from __future__ import annotations

from typing import Any

from tangine import Context, Specs, arg

from ._totp import totp_validate


def verify_otp(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """TOTP 코드 검증 rule(Go VerifyOTP).

    code가 secret으로 지금 맞으면 +1, 아니면 -1과 근거 "invalid OTP code" 오류.
    입력이 없거나 형이 틀리면 -1과 그 입력 오류.
    """
    try:
        code = arg(ctx, specs, "code", str)
        secret = arg(ctx, specs, "secret", str)
    except (ValueError, TypeError) as e:
        return -1.0, e
    if not totp_validate(code, secret):
        return -1.0, ValueError("invalid OTP code")
    return 1.0, None
