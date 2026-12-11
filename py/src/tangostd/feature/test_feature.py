import math
import os

import pytest
from toulmin import Graph, InSpec, MapContext, Specs

from tangostd.feature import (
    AttributeSpec, Funcs, PercentageSpec, RegionSpec, UserContext, has_attribute,
    is_beta_user, is_internal_staff, is_legacy_browser, is_region, is_user_in_percentage,
    new_flags,
)
from tangostd.feature.flags import _build_feature_context
from tangostd.feature.util import _arg_num, _hash_percentage, _spec_of


def _in(name, v):
    return InSpec(name, value=v)


def _p(name, *path):
    return InSpec(name, list(path))


def _ctx(**kv):
    c = MapContext()
    for k, v in kv.items():
        c.set(k, v)
    return c


def _err(ev):
    return isinstance(ev, Exception)


def _cycle_graph(name):
    def cycle_a(ctx, specs) -> tuple[float, object]:
        return 1, None

    def cycle_b(ctx, specs) -> tuple[float, object]:
        return 1, None

    g = Graph(name)
    a = g.rule(cycle_a)
    b = g.counter(cycle_b)
    b.attacks(a)
    a.attacks(b)
    return g


def _beta_graph(name):
    g = Graph(name)
    g.rule(is_beta_user).with_spec(_p("beta", "attributes", "beta"))
    return g


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_arg_num():
    ctx = MapContext()
    one = lambda v: Specs([_in("n", v)])  # noqa: E731
    assert _arg_num(ctx, one(0.25), "n") == 0.25
    assert _arg_num(ctx, one(3), "n") == 3
    for bad in ("x", math.nan, -math.inf, None, True):
        with pytest.raises((ValueError, TypeError)):
            _arg_num(ctx, one(bad), "n")
    with pytest.raises(ValueError):
        _arg_num(ctx, Specs([]), "n")


def test_non_finite():
    ctx = MapContext()
    v, ev = is_user_in_percentage(ctx, Specs([_in("user-id", "u1"), _in("percentage", math.inf)]))
    assert v == -1 and _err(ev)
    assert is_user_in_percentage(ctx, Specs([_in("user-id", "u1"), _in("percentage", 1.0)]))[0] == 1


def test_has_attribute_rule():
    ctx = MapContext()
    attrs = _in("attributes", {"plan": "pro"})
    value = _in("value", "pro")
    assert has_attribute(ctx, Specs([attrs, AttributeSpec(key="plan", value="pro")])) == (1, None)
    assert has_attribute(ctx, Specs([AttributeSpec(key="plan", value="free"), attrs])) == (-1, None)
    assert has_attribute(ctx, Specs([attrs, _in("key", "plan"), value])) == (1, None)
    assert has_attribute(ctx, Specs([attrs, _in("key", "tier"), value])) == (-1, None)
    for specs in ([attrs, value], [attrs, _in("key", "plan")],
                  [_in("attributes", "not-a-map"), AttributeSpec(key="plan", value="pro")]):
        v, ev = has_attribute(ctx, Specs(specs))
        assert v == -1 and _err(ev)


@pytest.mark.parametrize("rule,name", [
    (is_beta_user, "beta"), (is_internal_staff, "internal"), (is_legacy_browser, "legacy-browser"),
])
def test_flag_rules(rule, name):
    ctx = MapContext()
    assert rule(ctx, Specs([_in(name, True)])) == (1, None)
    assert rule(ctx, Specs([_in(name, False)])) == (-1, None)
    assert rule(ctx, Specs([])) == (-1, None)
    v, ev = rule(ctx, Specs([_in(name, "yes")]))
    assert v == -1 and _err(ev)


@pytest.mark.parametrize("rule,name,attr", [
    (is_beta_user, "beta", "beta"), (is_internal_staff, "internal", "internal"),
    (is_legacy_browser, "legacy-browser", "legacy_browser"),
])
def test_flag_rules_via_attributes(rule, name, attr):
    specs = Specs([_p(name, "attributes", attr)])
    assert rule(_ctx(attributes="not-a-map"), specs) == (-1, None)
    v, ev = rule(_ctx(attributes={attr: "yes"}), specs)
    assert v == -1 and _err(ev)
    assert rule(_ctx(attributes={attr: True}), specs)[0] == 1
    assert rule(_ctx(attributes={attr: False}), specs)[0] == -1
    assert rule(_ctx(attributes={}), specs)[0] == -1


def test_is_region_rule():
    ctx = MapContext()
    user = lambda v: _in("user-region", v)  # noqa: E731
    region = lambda v: _in("region", v)  # noqa: E731
    assert is_region(ctx, Specs([user("KR"), RegionSpec(region="KR")])) == (1, None)
    assert is_region(ctx, Specs([RegionSpec(region="KR"), user("US"), region("US")])) == (-1, None)
    assert is_region(ctx, Specs([user("KR"), region("KR")])) == (1, None)
    assert is_region(ctx, Specs([user("US"), region("KR")])) == (-1, None)
    for specs in ([user("KR")], [user(123), RegionSpec(region="KR")]):
        v, ev = is_region(ctx, Specs(specs))
        assert v == -1 and _err(ev)
    up = _p("user-region", "region")
    assert is_region(_ctx(region="KR"), Specs([up, RegionSpec(region="KR")]))[0] == 1
    assert is_region(_ctx(region="US"), Specs([up, RegionSpec(region="KR")]))[0] == -1
    v, ev = is_region(_ctx(region="KR"), Specs([up]))
    assert v == -1 and _err(ev)
    v, ev = is_region(_ctx(region=123), Specs([up, RegionSpec(region="KR")]))
    assert v == -1 and _err(ev)


def test_is_user_in_percentage_rule():
    ctx = MapContext()
    uid = _in("user-id", "user-123")
    pct = lambda v: _in("percentage", v)  # noqa: E731
    h = _hash_percentage("user-123")
    assert is_user_in_percentage(ctx, Specs([PercentageSpec(percentage=1.0), uid])) == (1, None)
    assert is_user_in_percentage(ctx, Specs([uid, PercentageSpec(percentage=0)])) == (-1, None)
    assert is_user_in_percentage(ctx, Specs([uid, pct(h + 0.01)])) == (1, None)
    assert is_user_in_percentage(ctx, Specs([uid, pct(h)])) == (-1, None)
    assert is_user_in_percentage(ctx, Specs([uid, pct(1)])) == (1, None)
    for specs in ([uid], [_in("user-id", 123), PercentageSpec(percentage=1.0)]):
        v, ev = is_user_in_percentage(ctx, Specs(specs))
        assert v == -1 and _err(ev)
    ip = _p("user-id", "id")
    v, ev = is_user_in_percentage(_ctx(id="user-123"), Specs([ip]))
    assert v == -1 and _err(ev)
    v, ev = is_user_in_percentage(_ctx(id=123), Specs([ip, PercentageSpec(percentage=1.0)]))
    assert v == -1 and _err(ev)


def test_same_attr():
    ctx = MapContext()
    attrs = {"tags": ["a"], "meta": {}, "plan": "pro", "nothing": None}
    cases = [
        ("tags", ["a"], -1), ("meta", {}, -1), ("absent", None, -1), ("nothing", None, 1),
        ("nothing", "x", -1), ("plan", 1, -1), ("plan", "pro", 1),
    ]
    for key, value, want in cases:
        specs = Specs([_in("attributes", attrs), _in("key", key), _in("value", value)])
        assert has_attribute(ctx, specs)[0] == want, (key, value)


def test_has_attribute_from_ctx():
    a = _p("attributes", "attributes")
    for attr, want in [({"plan": "pro"}, 1), ({"plan": "free"}, -1), ({}, -1)]:
        assert has_attribute(_ctx(attributes=attr), Specs([a, AttributeSpec(key="plan", value="pro")]))[0] == want
    v, ev = has_attribute(_ctx(attributes={"plan": "pro"}), Specs([a]))
    assert v == -1 and _err(ev)
    v, ev = has_attribute(_ctx(attributes="not-a-map"), Specs([a, AttributeSpec(key="plan", value="pro")]))
    assert v == -1 and _err(ev)


def test_spec_of():
    rs = RegionSpec(region="KR")
    specs = Specs([_in("user-region", "KR"), rs])
    assert _spec_of(specs, RegionSpec) is rs
    assert _spec_of(specs, PercentageSpec) is None
    assert _spec_of(None, RegionSpec) is None


def test_specs():
    assert AttributeSpec(key="beta", value=True).spec_name() == "AttributeSpec"
    assert PercentageSpec(percentage=0.5).spec_name() == "PercentageSpec"
    assert RegionSpec(region="KR").spec_name() == "RegionSpec"
    for bad in (AttributeSpec(key="", value=True), PercentageSpec(percentage=-0.1),
                PercentageSpec(percentage=1.1), RegionSpec(region="")):
        with pytest.raises(ValueError):
            bad.validate()
    AttributeSpec(key="beta", value=True).validate()
    PercentageSpec(percentage=0.5).validate()
    RegionSpec(region="KR").validate()


def test_build_feature_context():
    uc = UserContext(user="someUser", id="u-1", region="KR", attributes={"beta": True})
    ctx = _build_feature_context("myFeature", uc)
    assert ctx.get("featureName") == "myFeature"
    assert ctx.get("user") == "someUser"
    assert ctx.get("id") == "u-1"
    assert ctx.get("region") == "KR"
    assert ctx.get("attributes") == {"beta": True}


def test_flags_evaluate_trace():
    flags = new_flags()
    flags.register("dark-mode", _beta_graph("feature:dark-mode"))
    r = flags.evaluate_trace("dark-mode", UserContext(attributes={"beta": True}))
    assert r.enabled and r.trace
    with pytest.raises(KeyError):
        flags.evaluate_trace("missing", UserContext())
    flags.register("cycle", _cycle_graph("feature:cycle"))
    with pytest.raises(Exception):
        flags.evaluate_trace("cycle", UserContext())
    flags.register("empty", Graph("feature:empty"))
    r = flags.evaluate_trace("empty", UserContext())
    assert not r.enabled and r.verdict == -1
    flags.register("dark-mode-off", _beta_graph("feature:dark-mode-off"))
    assert not flags.evaluate_trace("dark-mode-off", UserContext(attributes={"beta": False})).enabled


def test_flags_is_enabled():
    flags = new_flags()
    flags.register("dark-mode", _beta_graph("feature:dark-mode"))
    assert flags.is_enabled("dark-mode", UserContext(attributes={"beta": True}))
    assert not flags.is_enabled("dark-mode", UserContext(attributes={"beta": False}))
    with pytest.raises(KeyError):
        flags.is_enabled("nonexistent", UserContext())
    flags.register("cycle", _cycle_graph("feature:cycle"))
    with pytest.raises(Exception):
        flags.is_enabled("cycle", UserContext())
    flags.register("empty", Graph("feature:empty"))
    assert not flags.is_enabled("empty", UserContext())


def test_flags_is_enabled_legacy_defeat():
    flags = new_flags()
    g = Graph("feature:dark-mode")
    beta = g.rule(is_beta_user).with_spec(_p("beta", "attributes", "beta"))
    legacy = g.counter(is_legacy_browser).with_spec(_p("legacy-browser", "attributes", "legacy_browser"))
    internal = g.except_(is_internal_staff).with_spec(_p("internal", "attributes", "internal"))
    legacy.attacks(beta)
    internal.attacks(legacy)
    flags.register("dark-mode", g)
    uc = UserContext(attributes={"beta": True, "legacy_browser": True, "internal": True})
    assert flags.is_enabled("dark-mode", uc)


def _two_flags():
    flags = new_flags()
    flags.register("a", _beta_graph("feature:a"))
    g2 = Graph("feature:b")
    g2.rule(is_region).with_spec(_p("user-region", "region")).with_spec(RegionSpec(region="KR"))
    flags.register("b", g2)
    return flags


def test_flags_list():
    assert _two_flags().list(UserContext(region="KR", attributes={"beta": True})) == ["a", "b"]
    assert _two_flags().list(UserContext(region="US", attributes={"beta": False})) == []
    assert new_flags().list(UserContext()) == []
    flags = new_flags()
    flags.register("cycle", _cycle_graph("feature:cycle"))
    with pytest.raises(Exception):
        flags.list(UserContext())


def test_flags_percentage_deterministic():
    flags = new_flags()
    g = Graph("feature:rollout")
    g.rule(is_user_in_percentage).with_spec(_p("user-id", "id")).with_spec(PercentageSpec(percentage=0.5))
    flags.register("rollout", g)
    uc = UserContext(id="user-42")
    assert flags.is_enabled("rollout", uc) == flags.is_enabled("rollout", uc)


def test_flags_register():
    flags = new_flags()
    g1, g2 = Graph("feature:a-v1"), Graph("feature:a-v2")
    flags.register("a", g1)
    assert flags.order == ["a"] and flags.features["a"] is g1
    flags.register("a", g2)
    assert flags.order == ["a"] and flags.features["a"] is g2


def test_hash_percentage():
    # FNV-1a 32비트 기준값: "" → 0x811c9dc5, "a" → 0xe40c292c.
    assert _hash_percentage("") == 0x811C9DC5 / 2**32
    assert _hash_percentage("a") == 0xE40C292C / 2**32
    # Go hashPercentage가 낸 값과 같다.
    assert _hash_percentage("user-123") == 0.5491302355658263
    assert _hash_percentage("u1") == 0.016642090631648898
    assert _hash_percentage("user-abc") == _hash_percentage("user-abc")
    counts = [0] * 10
    for i in range(10000):
        h = _hash_percentage(f"user-{i}")
        assert 0 <= h < 1
        counts[min(int(h * 10), 9)] += 1
    for c in counts:
        assert abs(c - 1000) / 1000 <= 0.25
