import email.message
import io
import os
import time
import urllib.error
import urllib.request
import urllib.response
from urllib.parse import parse_qs, urlsplit

import pytest
from toulmin import Graph, InSpec, MapContext, OutSpec, Specs, TraceEntry

from tangostd.errors import ServiceError
from tangostd.google import Funcs, fetch_tokeninfo, init, validate_claims
from tangostd.google import _claims as c
from tangostd.google import _http as h

TEST_CLIENT_ID = "test-client.apps.googleusercontent.com"
BASE_ENV = "TANGOSTD_GOOGLE_TEST_BASE"
CLIENT_ENV = "TANGOSTD_GOOGLE_TEST_CLIENT_ID"


class _Fake(urllib.request.BaseHandler):
    """프로세스 안에서 답하는 handler(Go roundTripFunc). 기본 HTTP handler보다 먼저 불린다."""
    handler_order = 100

    def __init__(self, status, body, err=None):
        self.status, self.body, self.err, self.seen = status, body, err, []

    def _open(self, req):
        self.seen.append(req)
        if self.err:
            raise urllib.error.URLError(self.err)
        r = urllib.response.addinfourl(io.BytesIO(self.body.encode()), email.message.Message(), req.full_url, self.status)
        r.msg = "fake"
        return r

    http_open = https_open = _open


@pytest.fixture
def fake():
    def install(status, body, err=None):
        f = _Fake(status, body, err)
        init(urllib.request.build_opener(f))
        return f.seen
    yield install
    init(None)


def status_of(err):
    return err.status if isinstance(err, ServiceError) else 0


def call(fn, ctx, specs):
    try:
        fn(ctx, specs)
    except Exception as e:  # noqa: BLE001
        return e
    return None


def valid_info():
    return {
        "iss": "https://accounts.google.com",
        "aud": TEST_CLIENT_ID,
        "sub": "1234567890",
        "email": "Person@Gmail.com",
        "email-verified": "true",
        "exp": str(int(time.time()) + 3600),
        "name": "홍길동",
    }


def validate(info):
    ctx = MapContext()
    err = call(validate_claims, ctx, Specs([InSpec("tokeninfo", value=info),
                                            InSpec("client-id-env", value=CLIENT_ENV), OutSpec("google", ["g"])]))
    return ctx.get("g"), err


def cyclic_graph():
    def ok(ctx, specs):
        return 1.0, None

    def no(ctx, specs):
        return 1.0, None
    g = Graph("cyclic")
    a, b = g.rule(ok), g.counter(no)
    a.attacks(b)
    b.attacks(a)
    return g


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_allowed_tokeninfo_url(fake, monkeypatch):
    cases = [("https://oauth2.googleapis.com", True), ("https://mock.test:8443", True),
             ("http://127.0.0.1:18090", True), ("http://localhost:18090", True), ("http://[::1]:18090", True),
             ("http://mock.test:9", False), ("http://10.0.0.5", False), ("ftp://127.0.0.1", False)]
    for base, ok in cases:
        assert h.allowed_tokeninfo_url(urlsplit(base + "/tokeninfo")) is ok, base
    ctx = MapContext()
    specs = Specs([InSpec("id-token", value="a.b.c"), InSpec("base-url-env", value=BASE_ENV), OutSpec("tokeninfo", ["info"])])
    seen = fake(200, '{"aud":"x"}')
    monkeypatch.setenv(BASE_ENV, "http://attacker.test")
    assert status_of(call(fetch_tokeninfo, ctx, specs)) == 401 and len(seen) == 0
    monkeypatch.setenv(BASE_ENV, "http://127.0.0.1:9")
    assert call(fetch_tokeninfo, ctx, specs) is None and len(seen) == 1
    fake(302, '{"aud":"x"}')
    assert status_of(call(fetch_tokeninfo, ctx, specs)) == 401
    fake(200, '{"name":"' + "a" * h.MAX_BODY_LEN + '"}')
    assert status_of(call(fetch_tokeninfo, ctx, specs)) == 401


def test_base_url(monkeypatch):
    env = "TANGOSTD_GOOGLE_TEST_BASE_URL"
    for env_name, value, want in (("", "", h.DEFAULT_BASE_URL), (env, "  ", h.DEFAULT_BASE_URL),
                                  (env, " http://127.0.0.1:8080// ", "http://127.0.0.1:8080")):
        monkeypatch.setenv(env, value)
        assert h.base_url(env_name) == want


def test_check_claims_messages():
    past = str(int(time.time()) - 60)
    cases = [
        ({"aud": "x"}, "google: audience mismatch"),
        ({"iss": "x"}, "google: unexpected issuer"),
        ({"exp": "x"}, "google: invalid exp"),
        ({"exp": past}, "google: token expired"),
        ({"email-verified": "false"}, "google: email not verified"),
        ({"sub": ""}, "google: missing subject or email"),
        ({"aud": "x", "iss": "x", "exp": "x", "email-verified": "false", "sub": ""}, "google: audience mismatch"),
        ({"iss": "x", "exp": past, "sub": ""}, "google: unexpected issuer"),
        ({"exp": "x", "email-verified": "false"}, "google: invalid exp"),
        ({"exp": past, "email": "bad"}, "google: token expired"),
        ({"email-verified": "no", "email": "bad"}, "google: email not verified"),
    ]
    for mutate, want in cases:
        info = valid_info()
        info.update(mutate)
        with pytest.raises(Exception) as ei:
            c.check_claims(info, TEST_CLIENT_ID)
        assert str(ei.value) == want
    with pytest.raises(Exception, match="google: client id is not configured"):
        c.check_claims(valid_info(), "")
    with pytest.raises(Exception, match="google: audience mismatch"):
        c.check_claims(None, TEST_CLIENT_ID)


def test_check_claims(monkeypatch):
    got = c.check_claims(valid_info(), TEST_CLIENT_ID)
    assert got == {"sub": "1234567890", "email": "person@gmail.com", "display-name": "홍길동"}
    info = valid_info()
    info["name"] = "  "
    assert c.check_claims(info, TEST_CLIENT_ID)["display-name"] == "person"
    info["name"] = "가" * 150
    assert c.check_claims(info, TEST_CLIENT_ID)["display-name"] == "가" * 100
    monkeypatch.setattr(c, "claims_graph", cyclic_graph())
    with pytest.raises(Exception):
        c.check_claims(valid_info(), TEST_CLIENT_ID)


def test_claim():
    m = {"sub": "123", "exp": 9}
    assert c.claim(m, "sub") == "123" and c.claim(m, "email") == "" and c.claim(m, "exp") == ""
    assert c.claim(None, "sub") == ""


def test_claims_exp():
    for info, exp, ok in (({"exp": "1700000000"}, 1700000000, True), ({"exp": " 42 "}, 42, True),
                          ({"exp": "soon"}, 0, False), ({}, 0, False)):
        ctx = MapContext()
        ctx.set("tokeninfo", info)
        assert c.claims_exp(ctx) == (exp, ok)


def test_claims_fact():
    for info, set_, want in (({"aud": "app"}, True, "app"), (None, False, ""), ("aud=app", True, "")):
        ctx = MapContext()
        if set_:
            ctx.set("tokeninfo", info)
        assert c.claims_fact(ctx, "aud") == want


def test_claims_graph(monkeypatch):
    assert str(c.first_rebuttal(None)) == "google: claims rejected"
    monkeypatch.setattr(c, "claims_graph", cyclic_graph())
    with pytest.raises(Exception):
        c.check_claims(valid_info(), TEST_CLIENT_ID)


def test_current_client():
    init(None)
    assert h.current_client() is h._default_opener
    o = urllib.request.OpenerDirector()
    init(o)
    try:
        assert h.current_client() is o
    finally:
        init(None)


def test_fetch_tokeninfo_errors(fake, monkeypatch):
    ctx = MapContext()

    def tok(s):
        return Specs([InSpec("id-token", value=s)])
    seen = fake(200, "{}")
    for bad in ("", "abc", "a.b", "a.b.c.d", "a..c", "a.b.c&aud=x", "a.b.c#x", "a b.c.d", "가.나.다", "a" * 4095 + ".b.c"):
        assert status_of(call(fetch_tokeninfo, ctx, tok(bad))) == 401, bad
    assert len(seen) == 0
    fake(400, '{"error":"invalid_token"}')
    assert status_of(call(fetch_tokeninfo, ctx, tok("a.b.c"))) == 401
    fake(200, "not json")
    assert status_of(call(fetch_tokeninfo, ctx, tok("a.b.c"))) == 401
    fake(0, "", err="down")
    assert status_of(call(fetch_tokeninfo, ctx, tok("a.b.c"))) == 401
    monkeypatch.setenv(BASE_ENV, "http://[::1")
    assert status_of(call(fetch_tokeninfo, ctx, Specs(tok("a.b.c") + [InSpec("base-url-env", value=BASE_ENV)]))) == 401
    fake(200, "{}")
    assert call(fetch_tokeninfo, ctx, Specs(tok("a.b.c") + [OutSpec("tokeninfo")])) is not None
    for specs in (Specs(), Specs(), Specs(tok("a.b.c") + [InSpec("base-url-env", value=1)])):
        err = call(fetch_tokeninfo, ctx, specs)
        assert err is not None and status_of(err) == 0


def test_fetch_tokeninfo(fake, monkeypatch):
    seen = fake(200, '{"iss":"https://accounts.google.com","aud":"cid","sub":"42","email":"a@b.c",'
                     '"email_verified":"true","exp":"9999999999","name":"A"}')
    ctx = MapContext()
    out = OutSpec("tokeninfo", ["info"])
    fetch_tokeninfo(ctx, Specs([InSpec("id-token", value="aaa.bbb-_.ccc"), out]))
    r = seen[0]
    u = urlsplit(r.full_url)
    assert r.get_method() == "GET" and u.netloc == "oauth2.googleapis.com" and u.path == "/tokeninfo"
    assert parse_qs(u.query)["id_token"] == ["aaa.bbb-_.ccc"]
    assert ctx.get("info") == {"iss": "https://accounts.google.com", "aud": "cid", "sub": "42", "email": "a@b.c",
                               "email-verified": "true", "exp": "9999999999", "name": "A"}
    monkeypatch.setenv(BASE_ENV, " http://127.0.0.1:9/ ")
    base = InSpec("base-url-env", value=BASE_ENV)
    fetch_tokeninfo(ctx, Specs([InSpec("id-token", value="a.b.c"), base, out]))
    u = urlsplit(seen[1].full_url)
    assert u.netloc == "127.0.0.1:9" and u.path == "/tokeninfo"
    monkeypatch.setenv(BASE_ENV, "")
    fetch_tokeninfo(ctx, Specs([InSpec("id-token", value="a.b.c"), base]))
    assert urlsplit(seen[2].full_url).netloc == "oauth2.googleapis.com"


def test_first_rebuttal():
    first, second = ValueError("first"), ValueError("second")
    assert str(c.first_rebuttal(None)) == "google: claims rejected"
    assert str(c.first_rebuttal([TraceEntry(role="rule", activated=True, evidence=first),
                                 TraceEntry(role="counter", activated=False, evidence=first),
                                 TraceEntry(role="counter", activated=True, evidence="text")])) == "google: claims rejected"
    assert c.first_rebuttal([TraceEntry(role="counter", activated=False, evidence=second),
                             TraceEntry(role="counter", activated=True, evidence=first),
                             TraceEntry(role="counter", activated=True, evidence=second)]) is first


def test_get_tokeninfo(fake):
    with pytest.raises(ValueError):
        h.get_tokeninfo("http://[::1", "a.b.c")
    seen = fake(200, "{}")
    with pytest.raises(ValueError):
        h.get_tokeninfo("http://example.com", "a.b.c")
    assert len(seen) == 0
    fake(0, "", err="down")
    with pytest.raises(Exception):
        h.get_tokeninfo(h.DEFAULT_BASE_URL, "a.b.c")
    fake(400, '{"error":"invalid_token"}')
    with pytest.raises(Exception):
        h.get_tokeninfo(h.DEFAULT_BASE_URL, "a.b.c")
    fake(200, "not json")
    with pytest.raises(ValueError):
        h.get_tokeninfo(h.DEFAULT_BASE_URL, "a.b.c")
    seen = fake(200, '{"iss":"accounts.google.com","aud":"app","sub":"1","email":"a@b.c","email_verified":"true","exp":"9","name":"A"}')
    info = h.get_tokeninfo("http://127.0.0.1:9", "a.b.c")
    assert info == h.Tokeninfo(iss="accounts.google.com", aud="app", sub="1", email="a@b.c", email_verified="true", exp="9", name="A")
    assert len(seen) == 1 and seen[0].full_url == "http://127.0.0.1:9/tokeninfo?id_token=a.b.c"


def test_identity_parts():
    cases = [
        (" 123 ", " Person@Gmail.com ", "123", "person@gmail.com", 6, True),
        (" ", "a@b.c", "", "a@b.c", 1, False),
        ("1", "person", "1", "person", -1, False),
        ("1", "@b.c", "1", "@b.c", 0, False),
        ("1", "a@", "1", "a@", 1, False),
        ("1", "a" * 250 + "@x.com", "1", "a" * 250 + "@x.com", 250, False),
        ("1" * 256, "a@b.c", "1" * 256, "a@b.c", 1, False),
    ]
    for sub, email_, ws, we, wa, ok in cases:
        assert c.identity_parts(sub, email_) == (ws, we, wa, ok)


def test_is_base64url_part():
    for part, want in (("", False), ("AZaz09-_", True), ("ab=", False), ("a+b", False), ("가", False)):
        assert h.is_base64url_part(part) is want


def test_is_jwt_shape():
    for token, want in (("aa.bb.cc", True), ("", False), ("a" * (h.MAX_TOKEN_LEN - 3) + ".b.c", False),
                        ("a.b", False), ("a.b.c.d", False), ("a..c", False), ("a.b.c&x", False)):
        assert h.is_jwt_shape(token) is want


def _rule_case(fn, info, want, msg, **extra):
    ctx = MapContext()
    ctx.set("tokeninfo", info)
    for k, v in extra.items():
        ctx.set(k.replace("_", "-"), v)
    v, ev = fn(ctx, Specs())
    assert v == want
    assert (ev is None) if want == -1 else (str(ev) == msg)


def test_rules():
    m = "google: audience mismatch"
    for info, want in (({"aud": "app"}, -1), ({"aud": "other"}, 1), ({}, 1)):
        _rule_case(c._audience_mismatch, info, want, m, client_id="app")
    m = "google: email not verified"
    for info, want in (({"email-verified": "true"}, -1), ({"email-verified": "false"}, 1), ({"email-verified": "TRUE"}, 1)):
        _rule_case(c._email_not_verified, info, want, m)
    assert c._google_vouches(MapContext(), Specs()) == (1.0, None)
    m = "google: invalid exp"
    for info, want in (({"exp": "1700000000"}, -1), ({"exp": "tomorrow"}, 1), ({}, 1)):
        _rule_case(c._invalid_exp, info, want, m)
    m = "google: missing subject or email"
    for info, want in (({"sub": "1", "email": "a@b.c"}, -1), ({"sub": " ", "email": "a@b.c"}, 1), ({"sub": "1", "email": "a"}, 1)):
        _rule_case(c._missing_identity, info, want, m)
    m = "google: token expired"
    for info, want in (({"exp": "1001"}, -1), ({"exp": "x"}, -1), ({"exp": "1000"}, 1), ({"exp": "999"}, 1)):
        _rule_case(c._token_expired, info, want, m, now=1000)
    m = "google: unexpected issuer"
    for info, want in (({"iss": "accounts.google.com"}, -1), ({"iss": "https://accounts.google.com"}, -1),
                       ({"iss": "http://accounts.google.com"}, 1), ({"iss": "evil.example"}, 1)):
        _rule_case(c._unexpected_issuer, info, want, m)


def test_validate_claims_output(monkeypatch):
    monkeypatch.setenv(CLIENT_ENV, TEST_CLIENT_ID)
    g, err = validate(valid_info())
    assert err is None and g["sub"] == "1234567890" and g["email"] == "person@gmail.com"


def test_validate_claims_rejects(monkeypatch):
    monkeypatch.setenv(CLIENT_ENV, TEST_CLIENT_ID)
    now = int(time.time())
    cases = {
        "wrong audience": {"aud": "other.apps.googleusercontent.com"},
        "empty audience": {"aud": ""},
        "wrong issuer": {"iss": "https://evil.example"},
        "http issuer": {"iss": "http://accounts.google.com"},
        "expired": {"exp": str(now - 60)},
        "expires now": {"exp": str(now)},
        "non-numeric exp": {"exp": "tomorrow"},
        "exp not a string": {"exp": 9999999999},
        "email not verified": {"email-verified": "false"},
        "email verified case": {"email-verified": "TRUE"},
        "missing sub": {"sub": " "},
        "too long sub": {"sub": "1" * 256},
        "missing email": None,
        "email without at": {"email": "person"},
        "email starts with at": {"email": "@gmail.com"},
        "email ends with at": {"email": "person@"},
        "too long email": {"email": "a" * 250 + "@x.com"},
    }
    for name, mutate in cases.items():
        info = valid_info()
        if mutate is None:
            del info["email"]
        else:
            info.update(mutate)
        assert status_of(validate(info)[1]) == 401, name
    monkeypatch.setenv(CLIENT_ENV, "")
    info = valid_info()
    info["aud"] = ""
    assert status_of(validate(info)[1]) == 401
    ctx = MapContext()
    for specs in (Specs([InSpec("client-id-env", value="X")]), Specs([InSpec("tokeninfo", value=valid_info())]),
                  Specs([InSpec("tokeninfo", value="x"), InSpec("client-id-env", value="X")])):
        err = call(validate_claims, ctx, specs)
        assert err is not None and status_of(err) == 0


def test_validate_claims(monkeypatch):
    monkeypatch.setenv(CLIENT_ENV, " " + TEST_CLIENT_ID + " ")
    for iss in ("accounts.google.com", "https://accounts.google.com"):
        info = valid_info()
        info["iss"] = iss
        g, err = validate(info)
        assert err is None and g == {"sub": "1234567890", "email": "person@gmail.com", "display-name": "홍길동"}
    info = valid_info()
    info["name"] = "  "
    assert validate(info)[0]["display-name"] == "person"
    info["name"] = "가" * 150
    assert len(validate(info)[0]["display-name"]) == 100
