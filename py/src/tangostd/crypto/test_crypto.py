import base64
import os

import warnings

import pyotp
import pytest
from cryptography.hazmat.primitives.ciphers.aead import AESGCM
from toulmin import InSpec, MapContext, OutSpec, Specs

from tangostd.crypto import Funcs, decrypt, encrypt, generate_otp, hash_token, verify_otp

KEY = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_decrypt():
    aead = AESGCM(bytes.fromhex(KEY))
    nonce = bytes(12)
    sealed = nonce + aead.encrypt(nonce, b"secret", None)
    good = base64.b64encode(sealed).decode()
    ctx = MapContext()
    decrypt(ctx, Specs([InSpec("ciphertext", value=good), InSpec("key", value=KEY), OutSpec("plaintext", ["p"])]))
    assert ctx.get("p") == "secret"
    short = base64.b64encode(b"abc").decode()
    tampered = base64.b64encode(sealed + b"\x00").decode()
    cases = [(None, KEY), (good, None), ("!!!", KEY), (good, "zz"), (good, "0011"), (short, KEY), (tampered, KEY)]
    for i, (c, k) in enumerate(cases):
        s = Specs()
        if c is not None:
            s.append(InSpec("ciphertext", value=c))
        if k is not None:
            s.append(InSpec("key", value=k))
        with pytest.raises(Exception):
            decrypt(ctx, s)


def test_encrypt(monkeypatch):
    import sys

    m = sys.modules["tangostd.crypto.encrypt"]

    ctx = MapContext()
    encrypt(ctx, Specs([InSpec("plaintext", value="hello"), InSpec("key", value=KEY), OutSpec("ciphertext", ["c"])]))
    assert ctx.get("c")
    decrypt(ctx, Specs([InSpec("ciphertext", ["c"]), InSpec("key", value=KEY), OutSpec("plaintext", ["p"])]))
    assert ctx.get("p") == "hello"
    bad = [
        Specs(),
        Specs([InSpec("plaintext", value="x")]),
        Specs([InSpec("plaintext", value="x"), InSpec("key", value="zz")]),
        Specs([InSpec("plaintext", value="x"), InSpec("key", value="0011")]),
    ]
    for s in bad:
        with pytest.raises(Exception):
            encrypt(ctx, s)
    monkeypatch.setattr(m, "_random_bytes", lambda n: b"")
    with pytest.raises(Exception):
        encrypt(ctx, Specs([InSpec("plaintext", value="x"), InSpec("key", value=KEY)]))


def test_generate_otp():
    ctx = MapContext()
    issuer = InSpec("issuer", value="ACME")
    account = InSpec("account-name", value="user@example.com")
    generate_otp(ctx, Specs([issuer, account, OutSpec("secret", ["s"]), OutSpec("url", ["u"])]))
    assert ctx.get("s") and ctx.get("u").startswith("otpauth://totp/")
    assert pyotp.TOTP(ctx.get("s")).now()
    bad = [
        Specs(),
        Specs([issuer]),
        Specs([InSpec("issuer", value=""), account]),
        Specs([issuer, account, OutSpec("secret")]),
    ]
    for s in bad:
        with pytest.raises(Exception):
            generate_otp(ctx, s)


def test_hash_token():
    ctx = MapContext()
    hash_token(ctx, Specs([InSpec("token", value="abc"), OutSpec("hash", ["h"])]))
    assert ctx.get("h") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"
    with pytest.raises(ValueError):
        hash_token(ctx, Specs())


def test_verify_otp():
    secret = "JBSWY3DPEHPK3PXP"
    with warnings.catch_warnings():
        warnings.simplefilter("ignore")
        code = pyotp.TOTP(secret).now()
    ctx = MapContext()
    sec = InSpec("secret", value=secret)
    assert verify_otp(ctx, Specs([InSpec("code", value=code), sec])) == (1.0, None)
    bad = [Specs(), Specs([InSpec("code", value=code)]), Specs([InSpec("code", value="abcdef"), sec])]
    for s in bad:
        v, ev = verify_otp(ctx, s)
        assert v == -1 and ev is not None
