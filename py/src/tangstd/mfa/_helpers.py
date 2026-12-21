"""mfa 내부 도우미(Go consts.go, encodings.go, key_inputs.go, master_key.go, sub_key.go,
new_gcm.go, secret_aad.go, encrypt_secret.go, decrypt_secret.go, backup_hash.go,
normalize_backup_code.go, totp_code.go, match_step.go, now.go)."""
from __future__ import annotations

import base64
import binascii
import hashlib
import hmac
import os
import struct
import time

from cryptography.exceptions import InvalidTag
from cryptography.hazmat.primitives.ciphers.aead import AESGCM
from tangine import Context, Specs, arg

# TOTP 매개변수(RFC 6238: SHA-1, 6자리, 30초), 저장 형식 접두사, 백업 코드 수.
TOTP_DIGITS = 6
TOTP_PERIOD = 30
ENC_PREFIX = "v1:"
BACKUP_CODE_COUNT = 10

# 시험이 바꿔 끼우는 난수원과 시계(Go rand.Reader, now).
_random_bytes = os.urandom
_now = time.time


def random_bytes(n: int) -> bytes:
    return _random_bytes(n)


def now() -> float:
    return _now()


def b32(raw: bytes) -> str:
    """RFC 4648 base32, 덧붙임 없음(TOTP 시크릿)."""
    return base64.b32encode(raw).decode().rstrip("=")


def b32_decode(s: str) -> bytes:
    return base64.b32decode(s + "=" * (-len(s) % 8))


def lower_b32(raw: bytes) -> str:
    """소문자 base32, 덧붙임 없음(백업 코드)."""
    return b32(raw).lower()


def key_inputs(ctx: Context, specs: Specs) -> tuple[str, str]:
    """모든 mfa 함수가 같이 쓰는 입력: key-env(마스터 키가 든 환경 변수 이름)와 domain."""
    key_env = arg(ctx, specs, "key-env", str)
    domain = arg(ctx, specs, "domain", str)
    return key_env, domain


def master_key(key_env: str) -> bytes:
    """os.environ[key_env]를 부를 때마다 읽어 hex 64자로 푼다. 없거나 틀리면 오류."""
    try:
        k = bytes.fromhex(os.environ.get(key_env, "").strip())
    except ValueError:
        k = b""
    if len(k) != 32:
        raise ValueError(f"mfa: {key_env} must be 64 hex characters (32 bytes)")
    return k


def sub_key(key_env: str, domain: str, purpose: str) -> bytes:
    """용도별 키: HMAC-SHA256(master, domain + " mfa " + purpose)."""
    return hmac.new(master_key(key_env), (domain + " mfa " + purpose).encode(), hashlib.sha256).digest()


def new_gcm(key_env: str, domain: str) -> AESGCM:
    """"totp-secret v1" 하위 키로 만든 AES-256-GCM."""
    return AESGCM(sub_key(key_env, domain, "totp-secret v1"))


def secret_aad(domain: str, user_id: int) -> bytes:
    """암호화한 시크릿을 사용자에 묶는 AAD."""
    return f"{domain}-totp-secret:{user_id}".encode()


def encrypt_secret(key_env: str, domain: str, user_id: int, raw: bytes) -> str:
    """raw를 새 nonce와 사용자 AAD로 봉해 "v1:" + base64(nonce || ciphertext+tag)를 돌려준다."""
    gcm = new_gcm(key_env, domain)
    nonce = random_bytes(12)
    sealed = nonce + gcm.encrypt(nonce, raw, secret_aad(domain, user_id))
    return ENC_PREFIX + base64.b64encode(sealed).decode()


def decrypt_secret(key_env: str, domain: str, user_id: int, enc: str) -> bytes:
    """"v1:" 암호문을 user_id로 연다. 접두사·base64·키·길이·사용자가 틀리면 오류."""
    if not enc.startswith(ENC_PREFIX):
        raise ValueError("mfa: unknown totp secret format")
    try:
        data = base64.b64decode(enc[len(ENC_PREFIX):], validate=True)
    except binascii.Error as e:
        raise ValueError(f"illegal base64 data: {e}") from e
    gcm = new_gcm(key_env, domain)
    if len(data) < 12:
        raise ValueError("mfa: totp secret too short")
    try:
        return gcm.decrypt(data[:12], data[12:], secret_aad(domain, user_id))
    except InvalidTag as e:
        raise ValueError("cipher: message authentication failed") from e


def backup_hash(key: bytes, user_id: int, normalized: str) -> str:
    """정규화한 백업 코드를 사용자에 묶은 hex HMAC-SHA256."""
    return hmac.new(key, f"{user_id}:{normalized}".encode(), hashlib.sha256).hexdigest()


def normalize_backup_code(code: str) -> str:
    """앞뒤 공백을 자르고 "-", " ", "\\t"를 빼고 소문자로."""
    return code.strip().replace("-", "").replace(" ", "").replace("\t", "").lower()


def totp_code(key: bytes, step: int) -> str:
    """HOTP(key, step)을 6자리 십진수로."""
    s = hmac.new(key, struct.pack(">Q", step & 0xFFFFFFFFFFFFFFFF), hashlib.sha1).digest()
    off = s[-1] & 0x0F
    b = struct.unpack(">I", s[off:off + 4])[0] & 0x7FFFFFFF
    return f"{b % 1000000:06d}"


def match_step(key: bytes, code: str, cur: int, last_used: int) -> int:
    """cur-1..cur+1에서 last_used 이하(재사용)는 건너뛰고 상수 시간으로 비교한다.
    맞는 마지막 step, 없으면 -1."""
    matched = -1
    for step in range(cur - 1, cur + 2):
        if step <= last_used:
            continue
        if hmac.compare_digest(totp_code(key, step).encode(), code.encode()):
            matched = step
    return matched
