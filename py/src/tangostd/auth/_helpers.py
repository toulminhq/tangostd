"""auth 내부 도우미(Go claimsToMap, jwtSecret, parseToken, plainNumbers,
refreshTokenHash, signToken)."""
from __future__ import annotations

import dataclasses
import hashlib
import json
import os
from datetime import datetime, timedelta, timezone
from typing import Any

import jwt

from .config import Config, current_config

# 받아들이는 가장 짧은 HS256 서명 비밀(바이트). RFC 7518 §3.2.
MIN_SECRET_LEN = 32
# 모든 refresh 토큰의 typ 클레임.
REFRESH_TYP = "refresh"

# bcrypt 불일치 증거(Go bcrypt.ErrMismatchedHashAndPassword).
ERR_MISMATCHED = ValueError("crypto/bcrypt: hashedPassword is not the hash of the given password")

_random_bytes = os.urandom
_now = lambda: datetime.now(timezone.utc)  # noqa: E731

_I64_MIN, _I64_MAX = -(1 << 63), (1 << 63) - 1


def random_bytes(n: int) -> bytes:
    return _random_bytes(n)


def now() -> datetime:
    return _now()


def claims_to_map(v: Any) -> dict:
    """claims(dict, dataclass 또는 JSON으로 바뀌는 값)를 JSON 왕복으로 dict로 만든다.
    None은 빈 dict. JSON 객체가 아니면 오류."""
    if v is None:
        return {}
    if dataclasses.is_dataclass(v) and not isinstance(v, type):
        v = dataclasses.asdict(v)
    out = json.loads(json.dumps(v))
    if not isinstance(out, dict):
        raise TypeError(f"auth: claims must marshal to a JSON object, got {type(out).__name__}")
    return out


def jwt_secret(cfg: Config) -> str:
    if cfg.secret_env == "":
        raise ValueError("auth: SecretEnv not configured")
    secret = os.environ.get(cfg.secret_env, "")
    if secret == "":
        raise ValueError(f"auth: {cfg.secret_env} not set")
    if len(secret.encode()) < MIN_SECRET_LEN:
        raise ValueError(f"auth: {cfg.secret_env} must be at least {MIN_SECRET_LEN} bytes")
    return secret


def sign_token(cfg: Config, ttl: timedelta, ttl_name: str, claims: Any) -> tuple[str, datetime]:
    """HS256 JWT 서명. exp = 지금 + ttl, jti = 16 랜덤 바이트 hex, refresh면 typ."""
    secret = jwt_secret(cfg)
    if ttl <= timedelta(0):
        raise ValueError(f"auth: {ttl_name} not configured")
    try:
        m = claims_to_map(claims)
    except (TypeError, ValueError) as e:
        raise ValueError(f"auth: marshal claims: {e}") from e
    exp = now() + ttl
    m["exp"] = int(exp.timestamp())
    m["jti"] = random_bytes(16).hex()
    if ttl_name == "RefreshTTL":
        m["typ"] = REFRESH_TYP
    return jwt.encode(m, secret, algorithm="HS256"), exp


def parse_token(token: str) -> dict:
    """HS256만 받아 서명·만료를 검증하고 클레임을 돌려준다. exp 없으면 거부."""
    secret = jwt_secret(current_config())
    return jwt.decode(token, secret, algorithms=["HS256"], options={"require": ["exp"]})


def plain_numbers(v: Any) -> Any:
    """Go plainNumbers: int64에 들어가지 않는 정수는 float로 바꾼다(그 밖의 값은 그대로)."""
    if isinstance(v, bool):
        return v
    if isinstance(v, int):
        return v if _I64_MIN <= v <= _I64_MAX else float(v)
    if isinstance(v, dict):
        return {k: plain_numbers(e) for k, e in v.items()}
    if isinstance(v, list):
        return [plain_numbers(e) for e in v]
    return v


def refresh_token_hash(token: str) -> str:
    return hashlib.sha256(token.encode()).hexdigest()
