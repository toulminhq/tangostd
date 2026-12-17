import math
import os

import pytest
from toulmin import InSpec, MapContext, Specs

from tangostd.feature import AttributeSpec, Funcs, PercentageSpec, RegionSpec, has_attribute, is_beta_user, is_internal_staff, is_legacy_browser, is_region, is_user_in_percentage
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
