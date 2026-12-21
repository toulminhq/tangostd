from __future__ import annotations

import base64
import os

from cryptography.hazmat.primitives.ciphers.aead import AESGCM
from tangine import Context, Specs, arg

# _random_bytes는 nonce를 뽑는다. 시험에서 실패를 흉내 내려고 바꿔 끼운다(Go rand.Reader).
_random_bytes = os.urandom


def encrypt(ctx: Context, specs: Specs) -> None:
    """AES-256-GCM 암호화 do(Go Encrypt).

    plaintext와 key(hex, AES 키 크기)를 읽어 ciphertext = base64(nonce || sealed)를 쓴다.
    nonce는 부를 때마다 새로 뽑는다. hex·키 크기·nonce 읽기 실패는 오류다.
    """
    plaintext = arg(ctx, specs, "plaintext", str)
    key = arg(ctx, specs, "key", str)
    aead = AESGCM(bytes.fromhex(key))
    nonce = _random_bytes(12)
    if len(nonce) != 12:
        raise ValueError("unexpected EOF")
    sealed = nonce + aead.encrypt(nonce, plaintext.encode(), None)
    specs.set(ctx, "ciphertext", base64.b64encode(sealed).decode())
