import hashlib
import os
from dataclasses import dataclass
from datetime import datetime, timedelta, timezone

import bcrypt
import jwt
import pytest
from toulmin import InSpec, MapContext, OutSpec, Specs

from tangostd.auth import (
    DUMMY_HASH, ERR_NO_PASSWORD_HASH, Config, Funcs, configure, generate_reset_token,
    hash_password, hash_refresh_token, issue_token, new_opaque_token, refresh_rotate,
    refresh_token, verify_password, verify_token,
)
from tangostd.auth import _helpers as h
from tangostd.auth.config import current_config

TEST_SECRET = "test-secret-test-secret-test-secret-xx"


@dataclass
class SampleClaim:
    user_id: int = 0
    email: str = ""
    role: str = ""
    org_id: int = 0


@pytest.fixture
def jwt_config(monkeypatch):
    monkeypatch.setenv("JWT_SECRET", TEST_SECRET)
    configure(Config(secret_env="JWT_SECRET", access_ttl=timedelta(minutes=1), refresh_ttl=timedelta(hours=1)))
    yield
    configure(Config())


def utcnow():
    return datetime.now(timezone.utc)


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_verify_password():
    ctx = MapContext()
    hashed = bcrypt.hashpw(b"s3cret", bcrypt.gensalt(4)).decode()

    def specs(hv, p):
        return Specs([InSpec("password-hash", value=hv), InSpec("password", value=p)])

    assert verify_password(ctx, specs(hashed, "s3cret")) == (1.0, None)
    assert verify_password(ctx, specs(hashed, "wrong")) == (-1.0, h.ERR_MISMATCHED)
    v, ev = verify_password(ctx, specs(DUMMY_HASH, "anything"))
    assert v == -1 and ev is not None
    v, ev = verify_password(ctx, specs("short", "x"))
    assert v == -1 and isinstance(ev, ValueError) and ev is not h.ERR_MISMATCHED
    assert verify_password(ctx, Specs([InSpec("password", value="x")])) == (-1.0, ERR_NO_PASSWORD_HASH)
    assert verify_password(ctx, specs("", "dummy")) == (-1.0, ERR_NO_PASSWORD_HASH)
    v, ev = verify_password(ctx, specs(42, "x"))
    assert v == -1 and ev is not None and ev is not ERR_NO_PASSWORD_HASH
    v, ev = verify_password(ctx, Specs([InSpec("password-hash", value=hashed)]))
    assert v == -1 and ev is not None


def test_hash_password():
    ctx = MapContext()
    out = OutSpec("hashed-password", ["h"])
    hash_password(ctx, Specs([InSpec("password", value="s3cret"), out]))
    assert bcrypt.checkpw(b"s3cret", ctx.get("h").encode())
    with pytest.raises(ValueError):
        hash_password(ctx, Specs([out]))
    with pytest.raises(ValueError):
        hash_password(ctx, Specs([InSpec("password", value="x" * 73), out]))
    with pytest.raises(ValueError):
        hash_password(ctx, Specs([InSpec("password", value="p"), OutSpec("hashed-password")]))


@pytest.mark.parametrize("fn", [new_opaque_token, generate_reset_token])
def test_new_opaque_token(fn):
    ctx = MapContext()
    specs = Specs([OutSpec("token", ["tok"]), OutSpec("hash", ["h"])])
    fn(ctx, specs)
    tok = ctx.get("tok")
    assert len(bytes.fromhex(tok)) == 32 and ctx.get("h") == hashlib.sha256(tok.encode()).hexdigest()
    fn(ctx, specs)
    assert ctx.get("tok") != tok
    with pytest.raises(ValueError):
        fn(ctx, Specs([OutSpec("token")]))
    with pytest.raises(ValueError):
        fn(ctx, Specs([OutSpec("hash")]))


def test_hash_refresh_token():
    ctx = MapContext()
    hash_refresh_token(ctx, Specs([InSpec("token", value="abc"), OutSpec("hash", ["h"])]))
    assert ctx.get("h") == hashlib.sha256(b"abc").hexdigest()
    with pytest.raises(ValueError):
        hash_refresh_token(ctx, Specs([OutSpec("hash", ["h"])]))


def test_claims_to_map():
    assert h.claims_to_map(None) == {}
    m = h.claims_to_map(SampleClaim(user_id=7, email="e"))
    assert m["user_id"] == 7 and m["email"] == "e"
    with pytest.raises(TypeError):
        h.claims_to_map(object())
    with pytest.raises(TypeError):
        h.claims_to_map("just a string")


def test_jwt_secret(monkeypatch):
    with pytest.raises(ValueError):
        h.jwt_secret(Config())
    cfg = Config(secret_env="AUTH_TEST_SECRET")
    monkeypatch.setenv("AUTH_TEST_SECRET", "")
    with pytest.raises(ValueError, match="^auth: AUTH_TEST_SECRET not set$"):
        h.jwt_secret(cfg)
    monkeypatch.setenv("AUTH_TEST_SECRET", "s" * 31)
    with pytest.raises(ValueError, match="^auth: AUTH_TEST_SECRET must be at least 32 bytes$"):
        h.jwt_secret(cfg)
    monkeypatch.setenv("AUTH_TEST_SECRET", "1" * 32)
    assert h.jwt_secret(cfg) == "1" * 32
    monkeypatch.setenv("AUTH_TEST_SECRET", "2" * 32)
    assert h.jwt_secret(cfg) == "2" * 32


def test_issue_token(jwt_config):
    ctx = MapContext()
    src = SampleClaim(user_id=1, email="a@b.c", role="admin", org_id=42)
    ctx.set("user", src)
    issue_token(ctx, Specs([InSpec("claims", ["user"]), OutSpec("access-token", ["access"]), OutSpec("expires-at", ["exp"])]))
    exp = ctx.get("exp")
    assert isinstance(exp, datetime) and utcnow() < exp <= utcnow() + timedelta(minutes=1)
    claims = h.parse_token(ctx.get("access"))
    for k in ("exp", "jti"):
        del claims[k]
    assert SampleClaim(**claims) == src
    issue_token(ctx, Specs([]))
    with pytest.raises(ValueError):
        issue_token(ctx, Specs([OutSpec("access-token")]))
    with pytest.raises(ValueError):
        issue_token(ctx, Specs([OutSpec("expires-at")]))
    configure(Config(secret_env="JWT_SECRET"))
    with pytest.raises(ValueError, match="^auth: AccessTTL not configured$"):
        issue_token(ctx, Specs([]))


def test_issue_token_large_id(jwt_config):
    big = 9007199254740993
    ctx = MapContext()
    ctx.set("user", {"user_id": big, "nested": {"ids": [big]}})
    issue_token(ctx, Specs([InSpec("claims", ["user"]), OutSpec("access-token", ["tok"])]))
    verify_token(ctx, Specs([InSpec("token", value=ctx.get("tok")), OutSpec("claims", ["claims"])]))
    c = ctx.get("claims")
    assert c["user_id"] == big and c["nested"]["ids"][0] == big


def test_refresh_token(jwt_config):
    ctx = MapContext()
    refresh_token(ctx, Specs([
        InSpec("claims", value={"user_id": 7}),
        OutSpec("refresh-token", ["r"]), OutSpec("expires-at", ["r-exp"]), OutSpec("hash", ["r-hash"]),
    ]))
    tok = ctx.get("r")
    assert ctx.get("r-hash") == h.refresh_token_hash(tok)
    assert ctx.get("r-exp") >= utcnow() + timedelta(minutes=59)
    assert h.parse_token(tok)["user_id"] == 7
    for name in ("refresh-token", "expires-at", "hash"):
        with pytest.raises(ValueError):
            refresh_token(ctx, Specs([OutSpec(name)]))
    configure(Config(secret_env="JWT_SECRET", access_ttl=timedelta(minutes=1)))
    with pytest.raises(ValueError, match="^auth: RefreshTTL not configured$"):
        refresh_token(ctx, Specs([]))


def test_verify_token(jwt_config):
    cfg = current_config()
    tok, _ = h.sign_token(cfg, timedelta(minutes=1), "AccessTTL", SampleClaim(user_id=9, role="user"))
    ctx = MapContext()
    tin = InSpec("token", value=tok)
    verify_token(ctx, Specs([tin, OutSpec("claims", ["me"])]))
    me = ctx.get("me")
    assert me["user_id"] == 9 and me["role"] == "user"
    with pytest.raises(ValueError):
        verify_token(ctx, Specs([]))
    with pytest.raises(jwt.InvalidTokenError):
        verify_token(ctx, Specs([InSpec("token", value="garbage.not.jwt")]))
    with pytest.raises(ValueError):
        verify_token(ctx, Specs([tin, OutSpec("claims")]))


def test_verify_token_refuses_refresh(jwt_config):
    cfg = current_config()
    refresh, _ = h.sign_token(cfg, timedelta(hours=1), "RefreshTTL", SampleClaim(user_id=9))
    with pytest.raises(ValueError, match="^auth: refresh token used as access token$"):
        verify_token(MapContext(), Specs([InSpec("token", value=refresh), OutSpec("claims", ["me"])]))


@pytest.mark.filterwarnings("ignore::jwt.warnings.InsecureKeyLengthWarning")
def test_verify_token_expired_and_alg(jwt_config):
    now = int(utcnow().timestamp())
    expired = jwt.encode({"exp": now - 10}, TEST_SECRET, algorithm="HS256")
    with pytest.raises(jwt.ExpiredSignatureError):
        verify_token(MapContext(), Specs([InSpec("token", value=expired), OutSpec("claims", ["me"])]))
    hs512 = jwt.encode({"exp": now + 60}, TEST_SECRET, algorithm="HS512")
    with pytest.raises(jwt.InvalidAlgorithmError):
        verify_token(MapContext(), Specs([InSpec("token", value=hs512), OutSpec("claims", ["me"])]))


def test_parse_token_requires_exp(jwt_config):
    no_exp = jwt.encode({"user_id": 1}, TEST_SECRET, algorithm="HS256")
    with pytest.raises(jwt.MissingRequiredClaimError):
        h.parse_token(no_exp)


def test_sign_token_typ(jwt_config):
    cfg = current_config()
    access, _ = h.sign_token(cfg, timedelta(minutes=1), "AccessTTL", None)
    refresh, _ = h.sign_token(cfg, timedelta(hours=1), "RefreshTTL", None)
    assert "typ" not in h.parse_token(access)
    assert h.parse_token(refresh)["typ"] == h.REFRESH_TYP


def test_plain_numbers():
    assert h.plain_numbers({"a": [1, 1.5, 1 << 63], "b": True}) == {"a": [1, 1.5, float(1 << 63)], "b": True}


def test_refresh_rotate(jwt_config):
    ctx = MapContext()
    claims = {"user_id": 9007199254740993, "role": "admin", "org_id": 42}
    names = [("claims", "claims"), ("old-hash", "old"), ("access-token", "access"),
             ("refresh-token", "refresh"), ("refresh-hash", "refresh-hash"), ("expires-at", "exp")]
    outs = [OutSpec(n, [p]) for n, p in names]
    tin = lambda t: InSpec("refresh-token", value=t)  # noqa: E731
    tok, _ = h.sign_token(current_config(), timedelta(hours=2), "RefreshTTL", claims)

    with pytest.raises(ValueError):
        refresh_rotate(ctx, Specs([]))
    with pytest.raises(ValueError, match="^auth: verify refresh token:"):
        refresh_rotate(ctx, Specs([tin("garbage.not.jwt")]))
    access0, _ = h.sign_token(current_config(), timedelta(minutes=1), "AccessTTL", claims)
    with pytest.raises(ValueError, match="^auth: access token used as refresh token$"):
        refresh_rotate(ctx, Specs([tin(access0)]))

    refresh_rotate(ctx, Specs([tin(tok), *outs]))
    assert ctx.get("claims") == claims
    assert ctx.get("old") == h.refresh_token_hash(tok)
    new_refresh = ctx.get("refresh")
    assert new_refresh != tok and ctx.get("refresh-hash") == h.refresh_token_hash(new_refresh)
    assert ctx.get("exp") >= utcnow() + timedelta(minutes=59)
    a = h.parse_token(ctx.get("access"))
    assert a["user_id"] == 9007199254740993 and "typ" not in a
    r = h.parse_token(new_refresh)
    assert r["org_id"] == 42 and r["typ"] == h.REFRESH_TYP

    for i, (n, _) in enumerate(names):
        bad = list(outs)
        bad[i] = OutSpec(n)
        with pytest.raises(ValueError):
            refresh_rotate(ctx, Specs([tin(tok), *bad]))

    configure(Config(secret_env="JWT_SECRET", refresh_ttl=timedelta(hours=1)))
    with pytest.raises(ValueError, match="^auth: issue access token:"):
        refresh_rotate(ctx, Specs([tin(tok)]))
    configure(Config(secret_env="JWT_SECRET", access_ttl=timedelta(minutes=1)))
    with pytest.raises(ValueError, match="^auth: issue refresh token:"):
        refresh_rotate(ctx, Specs([tin(tok)]))
