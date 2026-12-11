import base64
import hashlib
import hmac
import os
from urllib.parse import parse_qs, urlsplit

import pytest
from toulmin import InSpec, MapContext, OutSpec, Specs

from tangostd.mfa import Funcs, check_totp, generate_backup_codes, hash_backup_code, new_totp_secret
from tangostd.mfa import _helpers as h

TEST_KEY_ENV = "TANGOSTD_MFA_TEST_KEY"
TEST_KEY = "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f"


def inp(name, v):
    return InSpec(name, value=v)


def out(name):
    return OutSpec(name, [name])


def bad_out(name):
    return OutSpec(name)


def key_specs(*rest):
    return Specs([inp("key-env", TEST_KEY_ENV), inp("domain", "nisabit"), *rest])


def missing_inputs(fn, all_):
    for i in range(len(all_)):
        with pytest.raises(Exception):
            fn(MapContext(), Specs(all_[:i] + all_[i + 1:]))


@pytest.fixture
def key(monkeypatch):
    monkeypatch.setenv(TEST_KEY_ENV, TEST_KEY)
    return monkeypatch


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_backup_codes(key):
    ctx = MapContext()
    generate_backup_codes(ctx, key_specs(inp("user-id", 5), out("codes"), out("hashes")))
    codes, hashes = ctx.get("codes"), ctx.get("hashes")
    assert len(codes) == 10 and len(hashes) == 10
    seen = set()
    for i, code in enumerate(codes):
        assert len(code) == 11 and code[5] == "-" and code not in seen
        seen.add(code)
        hash_backup_code(ctx, key_specs(inp("user-id", 5), inp("code", " " + code.upper() + "\t"), out("hash")))
        assert ctx.get("hash") == hashes[i]
        hash_backup_code(ctx, key_specs(inp("user-id", 6), inp("code", code), out("hash")))
        assert ctx.get("hash") != hashes[i]
    gen = key_specs(inp("user-id", 5))
    hsh = key_specs(inp("user-id", 5), inp("code", "x"))
    missing_inputs(generate_backup_codes, gen)
    missing_inputs(hash_backup_code, hsh)
    with pytest.raises(TypeError):
        hash_backup_code(ctx, key_specs(inp("user-id", 5), inp("code", 1)))
    with pytest.raises(ValueError):
        generate_backup_codes(ctx, Specs(gen + [bad_out("codes")]))
    key.setenv(TEST_KEY_ENV, "")
    with pytest.raises(ValueError):
        generate_backup_codes(ctx, gen)
    with pytest.raises(ValueError):
        hash_backup_code(ctx, hsh)


def test_backup_hash():
    k = b"k"
    want = hmac.new(k, b"42:abcd", hashlib.sha256).hexdigest()
    assert h.backup_hash(k, 42, "abcd") == want
    assert h.backup_hash(k, 43, "abcd") != want and h.backup_hash(k, 42, "abce") != want


def test_check_totp(key):
    ctx = MapContext()
    raw = b"12345678901234567890"
    enc = h.encrypt_secret(TEST_KEY_ENV, "nisabit", 42, raw)
    fixed = 1_800_000_000
    key.setattr(h, "_now", lambda: float(fixed))
    step = fixed // 30

    def check(uid, code, last, *rest):
        specs = key_specs(inp("user-id", uid), inp("secret-enc", enc), inp("code", code),
                          inp("last-used-step", last), out("failed"), out("step"), *rest)
        check_totp(ctx, specs)
        return ctx.get("failed"), ctx.get("step")

    for off in (-1, 0, 1):
        c = h.totp_code(raw, step + off)
        assert check(42, " " + c[:3] + " " + c[3:], 0) == (False, step + off)
    assert check(42, h.totp_code(raw, step + 2), 0) == (True, 0)
    assert check(42, h.totp_code(raw, step), step)[0] is True
    for bad in ("12a456", "12345", "1234567"):
        assert check(42, bad, 0)[0] is True
    with pytest.raises(ValueError):
        check(43, h.totp_code(raw, step), 0)
    all_ = key_specs(inp("user-id", 42), inp("secret-enc", enc), inp("code", "000000"), inp("last-used-step", 0))
    missing_inputs(check_totp, all_)
    with pytest.raises(ValueError):
        check_totp(ctx, Specs(all_ + [bad_out("failed")]))
    key.setenv(TEST_KEY_ENV, "ab" * 32)
    with pytest.raises(ValueError):
        check(42, h.totp_code(raw, step), 0)


def test_decrypt_secret(key):
    enc = h.encrypt_secret(TEST_KEY_ENV, "nisabit", 7, b"raw")
    assert h.decrypt_secret(TEST_KEY_ENV, "nisabit", 7, enc) == b"raw"
    with pytest.raises(ValueError):
        h.decrypt_secret(TEST_KEY_ENV, "other", 7, enc)
    for bad in ("v2:abc", "v1:!!!", "v1:" + base64.b64encode(b"short").decode()):
        with pytest.raises(ValueError):
            h.decrypt_secret(TEST_KEY_ENV, "nisabit", 7, bad)
    key.setenv(TEST_KEY_ENV, "abcd")
    with pytest.raises(ValueError):
        h.decrypt_secret(TEST_KEY_ENV, "nisabit", 7, enc)
    with pytest.raises(ValueError):
        h.encrypt_secret(TEST_KEY_ENV, "nisabit", 7, b"raw")


def test_generate_backup_codes_skips_duplicates(key):
    stream = bytearray(bytes(14))
    for i in range(1, 11):
        stream += bytes([i]) * 7
    buf = iter([bytes(stream[j:j + 7]) for j in range(0, len(stream), 7)])
    key.setattr(h, "_random_bytes", lambda n: next(buf))
    ctx = MapContext()
    generate_backup_codes(ctx, key_specs(inp("user-id", 1), out("codes")))
    codes = ctx.get("codes")
    assert len(codes) == 10 and codes[0] == "aaaaa-aaaaa" and codes[1] != codes[0]


def test_key_inputs():
    ctx = MapContext()
    with pytest.raises(ValueError):
        h.key_inputs(ctx, Specs([inp("domain", "nisabit")]))
    with pytest.raises(ValueError):
        h.key_inputs(ctx, Specs([inp("key-env", TEST_KEY_ENV)]))
    assert h.key_inputs(ctx, key_specs()) == (TEST_KEY_ENV, "nisabit")


def test_master_key(monkeypatch):
    for value, want in ((" " + TEST_KEY + " ", TEST_KEY), ("", None), ("zz", None), ("0001", None)):
        monkeypatch.setenv(TEST_KEY_ENV, value)
        if want is None:
            with pytest.raises(ValueError):
                h.master_key(TEST_KEY_ENV)
        else:
            assert h.master_key(TEST_KEY_ENV).hex() == want


def test_match_step():
    k = b"12345678901234567890"
    cases = [
        (h.totp_code(k, 100), 100, 0, 100),
        (h.totp_code(k, 99), 100, 0, 99),
        (h.totp_code(k, 101), 100, 0, 101),
        (h.totp_code(k, 99), 100, 99, -1),
        (h.totp_code(k, 97), 100, 0, -1),
        ("abcdef", 100, 0, -1),
    ]
    for code, cur, last, want in cases:
        assert h.match_step(k, code, cur, last) == want


def test_new_gcm(monkeypatch):
    monkeypatch.setenv(TEST_KEY_ENV, "")
    with pytest.raises(ValueError):
        h.new_gcm(TEST_KEY_ENV, "nisabit")
    monkeypatch.setenv(TEST_KEY_ENV, TEST_KEY)
    g = h.new_gcm(TEST_KEY_ENV, "nisabit")
    nonce = bytes(12)
    assert len(g.encrypt(nonce, b"", None)) == 16


def test_new_totp_secret(key):
    ctx = MapContext()
    args = [inp("user-id", 42), inp("account-name", "a@b.c"), inp("issuer", "nisabit")]
    outs = [out("secret"), out("secret-enc"), out("otpauth-uri")]
    new_totp_secret(ctx, key_specs(*args, *outs))
    secret, enc, uri = ctx.get("secret"), ctx.get("secret-enc"), ctx.get("otpauth-uri")
    assert enc.startswith("v1:") and secret not in enc
    u = urlsplit(uri)
    q = {k: v[0] for k, v in parse_qs(u.query).items()}
    assert u.scheme == "otpauth" and u.netloc == "totp" and u.path == "/nisabit:a@b.c"
    assert q == {"secret": secret, "issuer": "nisabit", "digits": "6", "period": "30", "algorithm": "SHA1"}
    assert len(h.b32_decode(secret)) == 20
    missing_inputs(new_totp_secret, key_specs(*args))
    with pytest.raises(ValueError):
        new_totp_secret(ctx, key_specs(inp("user-id", 0), args[1], args[2]))
    for bad in ("secret", "secret-enc", "otpauth-uri"):
        with pytest.raises(ValueError):
            new_totp_secret(ctx, key_specs(*args, bad_out(bad)))
    key.setenv(TEST_KEY_ENV, "")
    with pytest.raises(ValueError):
        new_totp_secret(ctx, key_specs(*args))


def test_normalize_backup_code():
    for i, want in {" ABCD-EFGH ": "abcdefgh", "ab cd\tef": "abcdef", "": ""}.items():
        assert h.normalize_backup_code(i) == want


def test_secret_aad():
    assert h.secret_aad("nisabit", 42) == b"nisabit-totp-secret:42"


def test_sub_key(monkeypatch):
    monkeypatch.setenv(TEST_KEY_ENV, "bad")
    with pytest.raises(ValueError):
        h.sub_key(TEST_KEY_ENV, "nisabit", "totp-secret v1")
    monkeypatch.setenv(TEST_KEY_ENV, TEST_KEY)
    want = hmac.new(bytes.fromhex(TEST_KEY), b"nisabit mfa totp-secret v1", hashlib.sha256).digest()
    assert h.sub_key(TEST_KEY_ENV, "nisabit", "totp-secret v1") == want


def test_totp_code():
    k = b"12345678901234567890"
    cases = {59: "287082", 1111111109: "081804", 1111111111: "050471", 1234567890: "005924",
             2000000000: "279037", 20000000000: "353130"}
    for ts, want in cases.items():
        assert h.totp_code(k, ts // 30) == want
