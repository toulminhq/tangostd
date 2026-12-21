from __future__ import annotations

import pyotp
from tangine import Context, Specs, arg


def generate_otp(ctx: Context, specs: Specs) -> None:
    """TOTP 시크릿과 QR 프로비저닝 URL을 만드는 do(Go GenerateOTP).

    issuer와 account-name을 읽어 secret(base32, 20바이트)과 url(otpauth://totp/...)을 쓴다.
    issuer나 account-name이 비면 오류다(Go totp.Generate와 같다).
    """
    issuer = arg(ctx, specs, "issuer", str)
    account_name = arg(ctx, specs, "account-name", str)
    if issuer == "":
        raise ValueError("Issuer must be set")
    if account_name == "":
        raise ValueError("AccountName must be set")
    secret = pyotp.random_base32(32)
    url = pyotp.TOTP(secret).provisioning_uri(name=account_name, issuer_name=issuer)
    specs.set(ctx, "secret", secret)
    specs.set(ctx, "url", url)
