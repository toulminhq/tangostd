from __future__ import annotations

import base64
import binascii

from cryptography.hazmat.primitives.ciphers.aead import AESGCM
from tangine import Context, Specs, arg


def decrypt(ctx: Context, specs: Specs) -> None:
    """AES-256-GCM 복호화 do(Go Decrypt).

    ciphertext(Encrypt가 쓴 base64(nonce || sealed))와 key(hex)를 읽어 plaintext를 쓴다.
    base64·hex 오류, 키 크기 오류, "ciphertext too short", GCM 인증 실패는 오류다.
    """
    ciphertext = arg(ctx, specs, "ciphertext", str)
    key = arg(ctx, specs, "key", str)
    try:
        data = base64.b64decode(ciphertext, validate=True)
    except binascii.Error as e:
        raise ValueError(f"illegal base64 data: {e}") from e
    aead = AESGCM(bytes.fromhex(key))
    if len(data) < 12:
        raise ValueError("ciphertext too short")
    try:
        plaintext = aead.decrypt(data[:12], data[12:], None)
    except Exception as e:  # cryptography.exceptions.InvalidTag
        raise ValueError("cipher: message authentication failed") from e
    specs.set(ctx, "plaintext", plaintext.decode())
