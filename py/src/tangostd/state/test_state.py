"""state 시험(Go *_test.go 이식). Go json.Number는 str로, int64(n)은 n으로 옮겼다."""
import os
from dataclasses import dataclass, field
from datetime import datetime, timedelta, timezone

import pytest
from toulmin import Graph, InSpec, MapContext, Specs

from tangostd.state import (ExpirySpec, Funcs, OwnerSpec, TransitionContext, TransitionRequest,
                            is_current_state, is_expired, is_owner, new_machine)
from tangostd.state.build_state_context import _build_state_context
from tangostd.state.scalar_arg import _scalar_arg
from tangostd.state.scalar_form import _scalar_form


def is_admin(ctx, specs):
    return 1.0, None


def is_auth(ctx, specs):
    return 1.0, None


def cycle_a(ctx, specs):
    return 1.0, None


def cycle_b(ctx, specs):
    return 1.0, None


@dataclass
class _Resource:
    OwnerID: str = ""
    ExpiresAt: datetime = field(default_factory=lambda: datetime.now(timezone.utc))


def P(name, key):
    return InSpec(name, [key])


def V(name, v):
    return InSpec(name, value=v)


def now():
    return datetime.now(timezone.utc)


REQ = TransitionRequest(from_="pending", to="accepted", event="accept")


def state_graph(name="proposal:accept"):
    g = Graph(name)
    current = g.rule(is_current_state).with_spec(P("from", "from")).with_spec(P("current-state", "currentState"))
    return g, current


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_build_state_context():
    req = TransitionRequest(from_="draft", to="published", event="publish")
    tc = TransitionContext(current_state="draft", user="alice", resource="doc-1", metadata={"k": "v"},
                           user_id="u-1", resource_owner_id="u-1")
    ctx = _build_state_context(req, tc)
    want = {"from": "draft", "to": "published", "event": "publish", "currentState": "draft", "user": "alice",
            "resource": "doc-1", "userID": "u-1", "resourceOwnerID": "u-1"}
    for k, v in want.items():
        assert ctx.get(k) == v, k
    assert ctx.get("metadata")["k"] == "v"


def test_specs():
    assert ExpirySpec().spec_name() == "ExpirySpec" and ExpirySpec().validate() is None
    assert OwnerSpec().spec_name() == "OwnerSpec" and OwnerSpec().validate() is None


def test_is_current_state_missing_key():
    got, ev = is_current_state(MapContext(), Specs([P("from", "from"), P("current-state", "currentState")]))
    assert got == -1 and isinstance(ev, Exception)


@pytest.mark.parametrize("from_,current,want", [("pending", "pending", 1), ("pending", "accepted", -1)])
def test_is_current_state(from_, current, want):
    ctx = MapContext()
    ctx.set("from", from_)
    ctx.set("currentState", current)
    assert is_current_state(ctx, Specs([P("from", "from"), P("current-state", "currentState")]))[0] == want


@pytest.mark.parametrize("name,a,b,want,want_err", [
    ("int = string", 2, "2", 1, False),
    ("int = json.Number", 2, "2", 1, False),
    ("string = string", "pending", "pending", 1, False),
    ("int != other int", 2, 3, -1, False),
    ("empty both", "", "", -1, False),
    ("nil both", None, None, -1, False),
    ("bool from", False, "false", -1, True),
    ("bool current-state", "true", True, -1, True),
])
def test_is_current_state_value_types(name, a, b, want, want_err):
    got, ev = is_current_state(MapContext(), Specs([V("from", a), V("current-state", b)]))
    assert got == want and isinstance(ev, Exception) == want_err and (want_err or ev is None)


def test_is_current_state_rule():
    ctx = MapContext()
    ctx.set("from", "pending")
    ctx.set("currentState", "pending")
    f, c = P("from", "from"), P("current-state", "currentState")
    for name, specs, want, want_err in [
        ("match", [f, c], 1, False),
        ("mismatch", [V("from", "draft"), c], -1, False),
        ("from missing", [c], -1, True),
        ("current-state missing", [f], -1, True),
    ]:
        got, ev = is_current_state(ctx, Specs(specs))
        assert got == want and isinstance(ev, Exception) == want_err and (want_err or ev is None), name


def test_is_expired_empty_specs():
    got, ev = is_expired(MapContext(), Specs())
    assert got == -1 and isinstance(ev, Exception)


@pytest.mark.parametrize("delta,want", [(-1, 1), (1, -1)])
def test_is_expired(delta, want):
    assert is_expired(MapContext(), Specs([ExpirySpec(now() + timedelta(hours=delta))]))[0] == want


def test_is_expired_rule():
    past, future = now() - timedelta(hours=1), now() + timedelta(hours=1)
    ctx = MapContext()
    ctx.set("resource", _Resource(ExpiresAt=past))
    for name, specs, want, want_err in [
        ("ExpirySpec past", [V("from", "x"), ExpirySpec(past)], 1, False),
        ("ExpirySpec future", [ExpirySpec(future)], -1, False),
        ("ExpirySpec wins over input", [V("expires-at", past), ExpirySpec(future)], -1, False),
        ("in expires-at from ctx path", [InSpec("expires-at", ["resource", "ExpiresAt"])], 1, False),
        ("in expires-at future", [V("expires-at", future)], -1, False),
        ("expires-at missing", None, -1, True),
        ("expires-at wrong type", [V("expires-at", "tomorrow")], -1, True),
    ]:
        got, ev = is_expired(ctx, Specs(specs) if specs is not None else None)
        assert got == want and isinstance(ev, Exception) == want_err and (want_err or ev is None), name


@pytest.mark.parametrize("name,a,b,want,want_err", [
    ("int = int", 5, 5, 1, False),
    ("int = string", 5, "5", 1, False),
    ("string = int", "5", 5, 1, False),
    ("big int = string", 9007199254740993, "9007199254740993", 1, False),
    ("big int != neighbour", 9007199254740993, "9007199254740992", -1, False),
    ("int != other int", 5, 6, -1, False),
    ("int != other string", 5, "6", -1, False),
    ("leading zero is not 5", 5, "05", -1, False),
    ("decimal text is not 5", 5, "5.0", -1, False),
    ("exponent text is not 5", 5, "5e0", -1, False),
    ("nil both", None, None, -1, False),
    ("empty both", "", "", -1, False),
    ("nil vs 0", None, 0, -1, False),
    ("bool id", True, "true", -1, True),
    ("bool owner", "true", True, -1, True),
])
def test_is_owner_id_types(name, a, b, want, want_err):
    got, ev = is_owner(MapContext(), Specs([V("user-id", a), V("resource-owner-id", b)]))
    assert got == want and isinstance(ev, Exception) == want_err and (want_err or ev is None)


def test_is_owner_missing_key():
    got, ev = is_owner(MapContext(), Specs([P("user-id", "userID"), P("resource-owner-id", "resourceOwnerID")]))
    assert got == -1 and isinstance(ev, Exception)


@pytest.mark.parametrize("uid,owner,want", [("u1", "u1", 1), ("u1", "u2", -1)])
def test_is_owner(uid, owner, want):
    ctx = MapContext()
    ctx.set("userID", uid)
    ctx.set("resourceOwnerID", owner)
    specs = Specs([OwnerSpec(), P("user-id", "userID"), P("resource-owner-id", "resourceOwnerID")])
    assert is_owner(ctx, specs)[0] == want


def test_is_owner_rule():
    ctx = MapContext()
    ctx.set("userID", "u1")
    ctx.set("resourceOwnerID", "u1")
    u, o = P("user-id", "userID"), P("resource-owner-id", "resourceOwnerID")
    for name, specs, want, want_err in [
        ("owner", [OwnerSpec(), u, o], 1, False),
        ("not owner", [u, V("resource-owner-id", "u2")], -1, False),
        ("user-id missing", [o], -1, True),
        ("resource-owner-id missing", [u], -1, True),
    ]:
        got, ev = is_owner(ctx, Specs(specs))
        assert got == want and isinstance(ev, Exception) == want_err and (want_err or ev is None), name


def test_scalar_arg():
    for name, specs, want, want_err in [
        ("missing", None, "", True),
        ("nil", [V("id", None)], "", False),
        ("not scalar", [V("id", ["a"])], "", True),
        ("string", [V("id", "u1")], "u1", False),
        ("int", [V("id", 5)], "5", False),
        ("json.Number", [V("id", "5")], "5", False),
    ]:
        if want_err:
            with pytest.raises((ValueError, TypeError)):
                _scalar_arg(MapContext(), specs, "id")
        else:
            assert _scalar_arg(MapContext(), specs, "id") == want, name


def test_scalar_form():
    class Role(str):
        pass

    for v, want, ok in [
        ("u1", "u1", True), ("", "", True), (Role("admin"), "admin", True), ("42", "42", True),
        (5, "5", True), (-5, "-5", True), (9007199254740993, "9007199254740993", True),
        (18446744073709551615, "18446744073709551615", True),
        (0.1, "0.1", True), (1234567.0, "1234567", True), (5.5, "5.5", True), (1e21, "1000000000000000000000", True),
        (1e-7, "0.0000001", True),
        (None, "", False), (True, "", False), (["5"], "", False), (object(), "", False),
    ]:
        assert _scalar_form(v) == (want, ok), v


def test_machine_add():
    m = new_machine()
    g = Graph("test:add")
    m.add("pending", "accept", "accepted", g)
    tr = m._transitions["pending:accept"]
    assert (tr.from_, tr.event, tr.to, tr.graph) == ("pending", "accept", "accepted", g)
    assert m._order == ["pending:accept"]
    m.add("pending", "reject", "rejected", Graph("test:add2"))
    assert m._order == ["pending:accept", "pending:reject"]


def test_new_machine():
    m = new_machine()
    assert m._transitions == {}


def test_can_allowed():
    m = new_machine()
    g, _ = state_graph()
    m.add("pending", "accept", "accepted", g)
    assert m.can(REQ, TransitionContext(current_state="pending")) > 0


def test_can_state_mismatch():
    m = new_machine()
    g, _ = state_graph()
    m.add("pending", "accept", "accepted", g)
    assert m.can(REQ, TransitionContext(current_state="accepted")) <= 0


def cycle_graph():
    g = Graph("proposal:accept")
    a = g.rule(cycle_a)
    b = g.counter(cycle_b)
    b.attacks(a)
    a.attacks(b)
    return g


def test_can_cycle_error():
    m = new_machine()
    m.add("pending", "accept", "accepted", cycle_graph())
    with pytest.raises(RuntimeError):
        m.can(REQ, TransitionContext(current_state="pending"))


def test_can_empty_graph():
    m = new_machine()
    m.add("pending", "accept", "accepted", Graph("proposal:accept"))
    assert m.can(REQ, TransitionContext(current_state="pending")) == -1


def test_can_expired_with_override():
    m = new_machine()
    expires_at = now() - timedelta(hours=1)
    g, current = state_graph()
    expired = g.counter(is_expired).with_spec(ExpirySpec(expires_at))
    override = g.except_(is_admin)
    expired.attacks(current)
    override.attacks(expired)
    m.add("pending", "accept", "accepted", g)
    tc = TransitionContext(current_state="pending", resource=_Resource(ExpiresAt=expires_at))
    assert m.can(REQ, tc) > 0


def test_can_unregistered():
    with pytest.raises(LookupError):
        new_machine().can(REQ, TransitionContext(current_state="pending"))


def test_can_trace():
    m = new_machine()
    g, _ = state_graph()
    g.rule(is_auth)
    m.add("pending", "accept", "accepted", g)
    r = m.can_trace(REQ, TransitionContext(current_state="pending"))
    assert r.verdict > 0 and (r.from_, r.to, r.event) == ("pending", "accepted", "accept") and r.trace


def test_can_trace_cycle_error():
    m = new_machine()
    m.add("pending", "accept", "accepted", cycle_graph())
    with pytest.raises(RuntimeError):
        m.can_trace(REQ, TransitionContext(current_state="pending"))


def test_can_trace_empty_graph():
    m = new_machine()
    m.add("pending", "accept", "accepted", Graph("proposal:accept"))
    r = m.can_trace(REQ, TransitionContext(current_state="pending"))
    assert r.verdict == -1 and (r.from_, r.to, r.event) == ("pending", "accepted", "accept") and r.trace == []


def test_can_trace_unregistered():
    with pytest.raises(LookupError):
        new_machine().can_trace(REQ, TransitionContext(current_state="pending"))


def test_mermaid_empty():
    assert new_machine().mermaid() == "stateDiagram-v2\n"


def test_mermaid():
    m = new_machine()
    g1 = Graph("proposal:accept")
    g1.rule(is_current_state)
    m.add("pending", "accept", "accepted", g1)
    g2 = Graph("proposal:reject")
    g2.rule(is_current_state)
    m.add("pending", "reject", "rejected", g2)
    d = m.mermaid()
    assert "stateDiagram-v2" in d and "pending --> accepted : accept" in d and "pending --> rejected : reject" in d
