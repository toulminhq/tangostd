from __future__ import annotations

import binascii
import time
import warnings

import pyotp


def totp_validate(code: str, secret: str, now: float | None = None) -> bool:
    """pquerna/otp totp.Validate와 같게 검사한다: 6자리, SHA1, 30초, 앞뒤 한 주기 허용.
    secret이 base32가 아니면 False."""
    if len(code) != 6:
        return False
    try:
        with warnings.catch_warnings():
            # pquerna/otp는 80비트 시크릿도 받는다. pyotp의 짧은 시크릿 경고는 끈다.
            warnings.simplefilter("ignore")
            return pyotp.TOTP(secret.upper()).verify(code, for_time=now if now is not None else time.time(), valid_window=1)
    except (binascii.Error, ValueError):
        return False
