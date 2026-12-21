from __future__ import annotations

from urllib.parse import quote, urlencode

from tangine import Context, Specs, arg

from . import _helpers as h


def new_totp_secret(ctx: Context, specs: Specs) -> None:
    """TOTP 시크릿을 새로 만드는 do(Go NewTotpSecret).

    입력: user-id(> 0), account-name, issuer, key-env, domain. 20바이트를 뽑아
    secret(base32, 덧붙임 없음), secret-enc("v1:" + base64(nonce || AES-256-GCM), AAD는 user-id),
    otpauth-uri를 쓴다. user-id가 0 이하이거나 마스터 키가 없거나 틀리면 오류.
    """
    user_id = arg(ctx, specs, "user-id", int)
    account_name = arg(ctx, specs, "account-name", str)
    issuer = arg(ctx, specs, "issuer", str)
    key_env, domain = h.key_inputs(ctx, specs)
    if user_id <= 0:
        raise ValueError("mfa: user id required")
    raw = h.random_bytes(20)
    enc = h.encrypt_secret(key_env, domain, user_id, raw)
    secret = h.b32(raw)
    q = {"secret": secret, "issuer": issuer, "algorithm": "SHA1",
         "digits": str(h.TOTP_DIGITS), "period": str(h.TOTP_PERIOD)}
    # Go url.PathEscape와 url.Values.Encode(키 정렬)를 따른다.
    uri = "otpauth://totp/" + quote(issuer + ":" + account_name, safe="$&+:=@") + "?" + urlencode(sorted(q.items()))
    specs.set(ctx, "secret", secret)
    specs.set(ctx, "secret-enc", enc)
    specs.set(ctx, "otpauth-uri", uri)
