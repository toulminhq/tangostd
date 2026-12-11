import os
from dataclasses import dataclass

import pytest
from toulmin import InSpec, MapContext, Specs

from tangostd.policy import (
    Funcs, HeaderSpec, IPListSpec, OwnerSpec, RoleSpec,
    has_header, is_authenticated, is_in_role, is_ip_in_list, is_owner, is_rate_limited,
)
from tangostd.policy.same_ip import _same_ip
from tangostd.policy.scalar import _is_nil_value, _scalar_arg, _scalar_form


@dataclass
class _User:
    ID: str = ""
    Role: str = ""
    Email: str = ""


class _MockLimiter:
    def __init__(self, limited):
        self.limited = limited

    def is_limited(self, key: str) -> bool:
        return self.limited.get(key, False)


def _ctx(**kv):
    c = MapContext()
    for k, v in kv.items():
        c.set(k, v)
    return c


def _in(name, v):
    return InSpec(name, value=v)


def _p(name, *path):
    return InSpec(name, list(path))


def _check(fn, ctx, cases):
    for name, specs, want, want_err in cases:
        got, ev = fn(ctx, Specs(specs))
        is_err = isinstance(ev, Exception)
        assert got == want and is_err == want_err and (want_err or ev is None), (name, got, ev)


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_has_header_rule():
    ctx = _ctx(headers={"X-Token": "secret", "X-Empty": ""}, bad="not-a-map")
    headers = _p("headers", "headers")
    _check(has_header, ctx, [
        ("HeaderSpec present", [headers, HeaderSpec("X-Token")], 1, False),
        ("HeaderSpec empty value", [HeaderSpec("X-Empty"), headers], -1, False),
        ("HeaderSpec absent", [headers, HeaderSpec("X-Other")], -1, False),
        ("in header present", [headers, _in("header", "X-Token")], 1, False),
        ("in header absent", [headers, _in("header", "X-Other")], -1, False),
        ("headers missing", [HeaderSpec("X-Token")], -1, False),
        ("header missing", [headers], -1, True),
        ("headers wrong type", [HeaderSpec("X-Token"), _p("headers", "bad")], -1, True),
    ])


def test_has_header():
    for headers, want in [({"X-Internal-Token": "secret"}, 1), ({}, -1), ({"X-Internal-Token": ""}, -1)]:
        got, _ = has_header(_ctx(headers=headers), Specs([_p("headers", "headers"), HeaderSpec("X-Internal-Token")]))
        assert got == want


def test_is_authenticated_rule():
    ctx = _ctx(user=_User(ID="u1"), nobody=None)
    _check(is_authenticated, ctx, [
        ("user from ctx path", [_p("user", "user")], 1, False),
        ("user literal", [_in("user", "alice")], 1, False),
        ("user nil", [_p("user", "nobody")], -1, False),
        ("user missing", [], -1, False),
    ])
    assert is_authenticated(MapContext(), Specs([_p("user", "user")])) == (-1, None)


def test_is_in_role_rule():
    ctx = _ctx(user=_User(ID="u1", Role="admin"), role="admin")
    user, user_role = _p("user", "user"), _p("user-role", "role")
    _check(is_in_role, ctx, [
        ("RoleSpec match", [user, user_role, RoleSpec("admin")], 1, False),
        ("RoleSpec mismatch", [RoleSpec("editor"), user, user_role], -1, False),
        ("RoleSpec wins over in role", [user, user_role, _in("role", "editor"), RoleSpec("admin")], 1, False),
        ("in role match", [user, user_role, _in("role", "admin")], 1, False),
        ("in role mismatch", [user, user_role, _in("role", "editor")], -1, False),
        ("no user", [user_role, RoleSpec("admin")], -1, False),
        ("user-role missing", [user, RoleSpec("admin")], -1, True),
        ("role missing", [user, user_role], -1, True),
        ("role wrong type", [user, user_role, _in("role", True)], -1, True),
        ("role number vs name", [user, user_role, _in("role", 1)], -1, False),
    ])


def test_is_in_role_value_types():
    user = _in("user", _User(ID="u1"))
    cases = [
        (2, "2", None, 1), (2, 2, None, 1), (2, None, RoleSpec("2"), 1),
        ("admin", "admin", None, 1), (2, "3", None, -1), ("admin", 1, None, -1),
        ("", "", None, -1), ("", None, RoleSpec(), -1), (None, "admin", None, -1),
    ]
    for have, want, spec, result in cases:
        specs = [user, _in("user-role", have), spec if spec is not None else _in("role", want)]
        assert is_in_role(MapContext(), Specs(specs)) == (result, None), (have, want, spec)


def test_is_ip_in_list_rule():
    ctx = _ctx(clientIP="1.2.3.4", badIP=12345)
    ip = _p("client-ip", "clientIP")
    block = IPListSpec("blocklist", ["9.9.9.9", "1.2.3.4"])
    other = IPListSpec("whitelist", ["10.0.0.1"])
    _check(is_ip_in_list, ctx, [
        ("IPListSpec in list", [ip, block], 1, False),
        ("IPListSpec not in list", [other, ip], -1, False),
        ("in list in list", [ip, _in("list", ["1.2.3.4"])], 1, False),
        ("in list empty", [ip, _in("list", [])], -1, False),
        ("list missing", [ip], -1, True),
        ("client-ip missing", [block], -1, True),
        ("client-ip wrong type", [block, _p("client-ip", "badIP")], -1, True),
    ])


def test_same_ip():
    for a, b, want in [
        ("10.0.0.1", "10.0.0.1", True), ("10.0.0.1", "::ffff:10.0.0.1", True),
        ("2001:DB8::1", "2001:db8::1", True), ("10.0.0.1", "10.0.0.2", False),
        ("", "", False), ("10.0.0.1", "", False), ("localhost", "localhost", True),
        ("localhost", "127.0.0.1", False),
    ]:
        assert _same_ip(a, b) is want, (a, b)
    ctx = MapContext()
    assert is_ip_in_list(ctx, Specs([IPListSpec("block", ["10.0.0.1"]), _in("client-ip", "::ffff:10.0.0.1")]))[0] == 1
    assert is_ip_in_list(ctx, Specs([_in("list", [""]), _in("client-ip", "")]))[0] == -1


def test_is_owner_rule():
    ctx = _ctx(user=_User(ID="u1"), userID="u1", resourceOwner="u1", otherOwner="u2")
    user, user_id = _p("user", "user"), _p("user-id", "userID")
    owner, other = _p("resource-owner", "resourceOwner"), _p("resource-owner", "otherOwner")
    _check(is_owner, ctx, [
        ("owner", [OwnerSpec(), user, user_id, owner], 1, False),
        ("not owner", [user, user_id, other], -1, False),
        ("no user", [user_id, owner], -1, False),
        ("user-id missing", [user, owner], -1, True),
        ("resource-owner missing", [user, user_id], -1, True),
    ])
    assert is_owner(MapContext(), Specs([OwnerSpec(), _p("user", "user")])) == (-1, None)


def test_is_owner_id_types():
    user = _in("user", _User(ID="5"))
    cases = [
        (5, 5, 1, False), (5, "5", 1, False), ("5", 5, 1, False),
        (9007199254740993, "9007199254740993", 1, False),
        (9007199254740993, "9007199254740992", -1, False),
        (5, 6, -1, False), (5, "6", -1, False), ("u1", "U1", -1, False),
        (5, "05", -1, False), (5, "5.0", -1, False), (5, "5e0", -1, False), (5, " 5", -1, False),
        (None, None, -1, False), ("", "", -1, False), (None, "", -1, False), (None, 0, -1, False),
        (True, "true", -1, True), ("true", True, -1, True),
    ]
    for uid, own, want, want_err in cases:
        got, ev = is_owner(MapContext(), Specs([user, _in("user-id", uid), _in("resource-owner", own)]))
        assert got == want and isinstance(ev, Exception) == want_err and (want_err or ev is None), (uid, own)


def test_is_rate_limited_rule():
    ctx = _ctx(rateLimiter=_MockLimiter({"1.2.3.4": True}), badLimiter="not-a-limiter")
    limiter = _p("rate-limiter", "rateLimiter")
    _check(is_rate_limited, ctx, [
        ("limited", [limiter, _in("client-ip", "1.2.3.4")], 1, False),
        ("not limited", [limiter, _in("client-ip", "5.6.7.8")], -1, False),
        ("limiter missing", [_in("client-ip", "1.2.3.4")], -1, False),
        ("limiter wrong type", [_p("rate-limiter", "badLimiter")], -1, True),
        ("client-ip missing", [limiter], -1, True),
    ])


def test_is_rate_limited_branches():
    specs = Specs([_p("rate-limiter", "rateLimiter"), _p("client-ip", "clientIP")])
    assert is_rate_limited(_ctx(clientIP="1.2.3.4"), specs) == (-1, None)
    assert is_rate_limited(_ctx(clientIP=12345, rateLimiter=_MockLimiter({"1.2.3.4": True})), specs)[0] == -1


def test_typed_nil_user():
    # 파이썬에는 형 있는 nil이 없다: None만 "사용자 없음"이다.
    ctx = MapContext()
    assert is_authenticated(ctx, Specs([_in("user", None)]))[0] == -1
    assert is_in_role(ctx, Specs([_in("user", None), _in("user-role", "admin"), _in("role", "admin")]))[0] == -1
    assert is_owner(ctx, Specs([_in("user", None), _in("user-id", "1"), _in("resource-owner", "1")]))[0] == -1
    real = _User(ID="1")
    assert is_authenticated(ctx, Specs([_in("user", real)]))[0] == 1
    assert is_owner(ctx, Specs([_in("user", real), _in("user-id", "1"), _in("resource-owner", "1")]))[0] == 1
    assert _is_nil_value(None) and not _is_nil_value(0)


def test_scalar_arg():
    cases = [
        ("missing", [], None, True), ("nil", [_in("id", None)], "", False),
        ("not scalar", [_in("id", ["a"])], None, True), ("string", [_in("id", "u1")], "u1", False),
        ("int", [_in("id", 5)], "5", False),
    ]
    for name, specs, want, want_err in cases:
        if want_err:
            with pytest.raises((ValueError, TypeError)):
                _scalar_arg(MapContext(), Specs(specs), "id")
        else:
            assert _scalar_arg(MapContext(), Specs(specs), "id") == want, name


def test_scalar_form():
    class Role(str):
        pass

    class UserID(int):
        pass

    cases = [
        ("u1", "u1", True), ("", "", True), (Role("admin"), "admin", True), (5, "5", True),
        (-5, "-5", True), (9007199254740993, "9007199254740993", True), (UserID(7), "7", True),
        (18446744073709551615, "18446744073709551615", True), (0.1, "0.1", True),
        (1234567.0, "1234567", True), (5.5, "5.5", True), (1e21, "1000000000000000000000", True),
        (None, "", False), (True, "", False), (["5"], "", False), (object(), "", False),
    ]
    for v, want, ok in cases:
        assert _scalar_form(v) == (want, ok), v


def test_specs():
    assert HeaderSpec().spec_name() == "HeaderSpec"
    assert IPListSpec().spec_name() == "IPListSpec"
    assert OwnerSpec().spec_name() == "OwnerSpec"
    assert RoleSpec().spec_name() == "RoleSpec"
    for bad in (HeaderSpec(""), IPListSpec(""), RoleSpec("")):
        with pytest.raises(ValueError):
            bad.validate()
    HeaderSpec("X-Test").validate()
    IPListSpec("blocklist").validate()
    RoleSpec("admin").validate()
    OwnerSpec().validate()


def test_rules_in_graph():
    # Go guard 시험의 판정 부분: 인증된 사용자 허용, 차단 IP는 except로 막는다.
    from toulmin import Graph
    g = Graph("policy")
    auth = g.rule(is_authenticated).with_spec(_p("user", "user"))
    blocked = g.except_(is_ip_in_list).with_spec(IPListSpec("blocklist", ["1.2.3.4"])).with_spec(_p("client-ip", "clientIP"))
    blocked.attacks(auth)
    ok = g.evaluate(_ctx(user=_User(ID="u1"), clientIP="5.6.7.8"))
    assert ok and ok[0].verdict > 0
    denied = g.evaluate(_ctx(user=_User(ID="u1"), clientIP="1.2.3.4"))
    assert not denied or denied[0].verdict <= 0
    anon = g.evaluate(_ctx(user=None, clientIP="5.6.7.8"))
    assert not anon or anon[0].verdict <= 0
