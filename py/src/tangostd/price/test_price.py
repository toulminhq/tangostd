import math
import os

import pytest
from toulmin import InSpec, MapContext, Specs

from tangostd.price import BulkOrderSpec, Coupon, DiscountSpec, Funcs, MemberSpec, Promotion, has_active_promotion, has_coupon, is_already_discounted, is_bulk_order, is_member_level
from tangostd.price.calc_discount import _calc_discount
from tangostd.price.discount_arg import _discount_arg
from tangostd.price.num_arg import _num_arg


def _in(name, v):
    return InSpec(name, value=v)


def _p(name, *path):
    return InSpec(name, list(path))


def _ctx(**kv):
    c = MapContext()
    for k, v in kv.items():
        c.set(k, v)
    return c


def _is_err(ev):
    return isinstance(ev, Exception)


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_discount_arg():
    spec = DiscountSpec(name="spec")
    lit = DiscountSpec(name="literal")
    from_ctx = DiscountSpec(name="ctx")
    ctx = _ctx(discount=from_ctx)
    cases = [
        ("typed spec wins", [_in("discount", lit), spec], spec, False),
        ("discount input", [_in("discount", lit)], lit, False),
        ("discount from ctx path", [_p("discount", "discount")], from_ctx, False),
        ("missing", [], None, True),
        ("wrong type", [_in("discount", "SAVE30")], None, True),
        ("nil discount", [_in("discount", None)], None, True),
    ]
    for name, specs, want, want_err in cases:
        if want_err:
            with pytest.raises((ValueError, TypeError)):
                _discount_arg(ctx, Specs(specs))
        else:
            assert _discount_arg(ctx, Specs(specs)) is want, name


def test_non_finite():
    ctx = MapContext()
    disc = DiscountSpec(name="SAVE", rate=0.1)
    coupons = [Coupon(code="SAVE", min_price=100)]
    cases = [
        (is_bulk_order, [_in("quantity", math.inf), _in("min-quantity", 10)], -1),
        (is_bulk_order, [_in("quantity", 10), _in("min-quantity", 10)], 1),
        (has_coupon, [_in("discount", disc), _in("base-price", math.nan), _in("coupons", coupons)], -1),
        (has_coupon, [_in("discount", disc), _in("base-price", math.inf), _in("coupons", coupons)], -1),
        (has_coupon, [_in("discount", disc), _in("base-price", 200.0), _in("coupons", coupons)], 1),
    ]
    for rule, specs, want in cases:
        assert rule(ctx, Specs(specs))[0] == want


def test_num_arg():
    cases = [
        ("missing", [], 0, True),
        ("float", [_in("n", 9.99)], 9.99, False),
        ("int", [_in("n", 50)], 50, False),
        ("nil", [_in("n", None)], 0, True),
        ("string", [_in("n", "5")], 0, True),
        ("bool", [_in("n", True)], 0, True),
        ("NaN", [_in("n", math.nan)], 0, True),
        ("+Inf", [_in("n", math.inf)], 0, True),
    ]
    for name, specs, want, want_err in cases:
        if want_err:
            with pytest.raises((ValueError, TypeError)):
                _num_arg(MapContext(), Specs(specs), "n")
        else:
            assert _num_arg(MapContext(), Specs(specs), "n") == want, name


def _check_rule(rule, ctx, cases, check_ev=True):
    for case in cases:
        name, specs, want, want_ev, want_err = case
        got, ev = rule(ctx, Specs(specs))
        assert got == want, name
        assert _is_err(ev) == want_err, (name, ev)
        if check_ev and not want_err:
            assert ev is want_ev, name


def test_has_active_promotion_inputs():
    db = DiscountSpec(name="blackfriday", fixed=5000)
    promos = _p("promotions", "promotions")
    ctx = _ctx(promotions=[Promotion(name="summer"), Promotion(name="blackfriday", active=True)])
    _check_rule(has_active_promotion, ctx, [
        ("typed spec active", [promos, db], 1, db, False),
        ("discount input active", [promos, _in("discount", db)], 1, db, False),
        ("not active", [promos, DiscountSpec(name="summer")], -1, None, False),
        ("missing discount", [promos], -1, None, True),
        ("missing promotions", [db], -1, None, True),
    ])


def test_has_coupon_inputs():
    db = DiscountSpec(name="SAVE30", rate=0.3)
    base = _p("base-price", "basePrice")
    coupons = _p("coupons", "coupons")
    ctx = _ctx(basePrice=10000.0, coupons=[Coupon(code="SAVE30", min_price=5000)])
    _check_rule(has_coupon, ctx, [
        ("typed spec meets min", [base, coupons, db], 1, db, False),
        ("discount input meets min", [base, coupons, _in("discount", db)], 1, db, False),
        ("under min", [_in("base-price", 3000), coupons, db], -1, None, False),
        ("missing discount", [base, coupons], -1, None, True),
        ("missing base-price", [coupons, db], -1, None, True),
        ("missing coupons", [base, db], -1, None, True),
    ])


def test_is_already_discounted_inputs():
    ctx = _ctx(requestMetadata={"discounted": True})
    meta = lambda m: [_in("request-metadata", m)]  # noqa: E731
    _check_rule(is_already_discounted, ctx, [
        ("discounted from ctx path", [_p("request-metadata", "requestMetadata")], 1, None, False),
        ("no key", meta({}), -1, None, False),
        # Go의 nil 맵(형 있는 nil)은 Python에 없다. None은 null 입력이라 오류다.
        ("None map", meta(None), -1, None, True),
        ("non-bool value", meta({"discounted": "yes"}), -1, None, False),
        ("missing", [], -1, None, True),
        ("wrong type", [_in("request-metadata", "not-a-map")], -1, None, True),
    ])


def test_is_bulk_order_inputs():
    qty = _in("quantity", 50)
    ctx = _ctx(quantity=100)
    _check_rule(is_bulk_order, ctx, [
        ("missing quantity", [BulkOrderSpec(min_quantity=10)], -1, None, True),
        ("non-numeric quantity", [_in("quantity", "many"), BulkOrderSpec(min_quantity=10)], -1, None, True),
        ("spec above", [qty, BulkOrderSpec(min_quantity=10)], 1, None, False),
        ("spec equal", [qty, BulkOrderSpec(min_quantity=50)], 1, None, False),
        ("spec below", [qty, BulkOrderSpec(min_quantity=51)], -1, None, False),
        ("min-quantity input above", [qty, _in("min-quantity", 50)], 1, None, False),
        ("min-quantity input below", [qty, _in("min-quantity", 100)], -1, None, False),
        ("min-quantity input missing", [qty], -1, None, True),
        ("quantity int from ctx path", [_p("quantity", "quantity"), BulkOrderSpec(min_quantity=100)], 1, None, False),
    ])


def test_is_member_level_inputs():
    db = DiscountSpec(name="gold", rate=0.1)
    gold = _p("membership", "membership")
    ctx = _ctx(membership="gold")
    _check_rule(is_member_level, ctx, [
        ("missing membership", [MemberSpec(level="gold", discount=db)], -1, None, True),
        ("spec match", [gold, MemberSpec(level="gold", discount=db)], 1, db, False),
        ("spec mismatch", [gold, MemberSpec(level="vip", discount=db)], -1, None, False),
        ("empty membership", [_in("membership", ""), _in("level", "")], -1, None, False),
        ("level input with discount", [gold, _in("level", "gold"), _in("discount", db)], 1, db, False),
        ("level input without discount", [gold, _in("level", "gold")], 1, None, False),
        ("level input missing", [gold], -1, None, True),
        ("discount wrong type", [gold, _in("level", "gold"), _in("discount", "gold")], -1, None, True),
    ])


def test_specs():
    assert BulkOrderSpec().spec_name() == "BulkOrderSpec"
    assert DiscountSpec().spec_name() == "DiscountSpec"
    assert MemberSpec().spec_name() == "MemberSpec"
    for bad in (BulkOrderSpec(min_quantity=0), BulkOrderSpec(min_quantity=-1),
                DiscountSpec(rate=-0.1), DiscountSpec(rate=1.1), DiscountSpec(rate=0.5, fixed=-1),
                MemberSpec(level="")):
        with pytest.raises(ValueError):
            bad.validate()
    BulkOrderSpec(min_quantity=5).validate()
    DiscountSpec(rate=0.5, fixed=5).validate()
    MemberSpec(level="gold").validate()


def test_calc_discount():
    cases = [
        (100, DiscountSpec(rate=0.1, fixed=5), 15),
        (100, DiscountSpec(rate=0.5, min=10), 50),
        (100, DiscountSpec(rate=0.01, min=10), 10),
        (100, DiscountSpec(rate=0.1, max=50), 10),
        (100, DiscountSpec(rate=0.9, max=20), 20),
        (100, DiscountSpec(rate=0.2, min=5, max=50), 20),
    ]
    for base, spec, want in cases:
        assert _calc_discount(base, spec) == want


def test_has_active_promotion_branches():
    promos = _p("promotions", "promotions")
    db = DiscountSpec(name="blackfriday", fixed=5000)
    got, ev = has_active_promotion(_ctx(promotions=[Promotion(name="blackfriday", active=True)]), Specs([promos]))
    assert got == -1 and _is_err(ev)
    assert has_active_promotion(_ctx(promotions="not-a-slice"), Specs([promos, db]))[0] == -1
    assert has_active_promotion(MapContext(), Specs([promos, db]))[0] == -1
    for ps, want in [([Promotion(name="blackfriday", active=True)], 1),
                     ([Promotion(name="blackfriday")], -1),
                     ([Promotion(name="summer", active=True)], -1),
                     ([], -1)]:
        assert has_active_promotion(_ctx(promotions=ps), Specs([promos, db]))[0] == want


def test_has_coupon_branches():
    base = _p("base-price", "basePrice")
    coupons = _p("coupons", "coupons")
    db = DiscountSpec(name="SAVE30", rate=0.3)
    cs = [Coupon(code="SAVE30", min_price=5000)]
    got, ev = has_coupon(_ctx(basePrice=10000.0, coupons=cs), Specs([base, coupons]))
    assert got == -1 and _is_err(ev)
    assert has_coupon(_ctx(basePrice="not-a-float", coupons=cs), Specs([base, coupons, db]))[0] == -1
    assert has_coupon(_ctx(basePrice=10000.0, coupons="not-a-slice"), Specs([base, coupons, db]))[0] == -1
    assert has_coupon(_ctx(basePrice=10000.0, coupons=["x"]), Specs([base, coupons, db]))[0] == -1
    assert has_coupon(_ctx(coupons=cs), Specs([base, coupons, db]))[0] == -1
    for bp, c, want in [(10000.0, cs, 1), (3000.0, cs, -1), (10000.0, [], -1)]:
        assert has_coupon(_ctx(basePrice=bp, coupons=c), Specs([base, coupons, db]))[0] == want


def test_is_already_discounted_branches():
    meta = Specs([_p("request-metadata", "requestMetadata")])
    got, ev = is_already_discounted(_ctx(requestMetadata="not-a-map"), meta)
    assert got == -1 and _is_err(ev)
    assert is_already_discounted(MapContext(), meta)[0] == -1
    assert is_already_discounted(_ctx(requestMetadata={"discounted": "yes"}), meta)[0] == -1
    assert is_already_discounted(_ctx(requestMetadata={"discounted": True}), meta)[0] == 1
    assert is_already_discounted(_ctx(requestMetadata={}), meta)[0] == -1


def test_is_bulk_order_branches():
    qty = _p("quantity", "quantity")
    got, ev = is_bulk_order(_ctx(quantity=100), Specs([qty]))
    assert got == -1 and _is_err(ev)
    assert is_bulk_order(_ctx(quantity="not-an-int"), Specs([qty, BulkOrderSpec(min_quantity=50)]))[0] == -1
    assert is_bulk_order(MapContext(), Specs([qty, BulkOrderSpec(min_quantity=50)]))[0] == -1
    for q, m, want in [(100, 50, 1), (50, 50, 1), (10, 50, -1)]:
        assert is_bulk_order(_ctx(quantity=q), Specs([qty, BulkOrderSpec(min_quantity=m)]))[0] == want


def test_is_member_level_branches():
    membership = _p("membership", "membership")
    got, ev = is_member_level(_ctx(membership="basic"), Specs([membership]))
    assert got == -1 and _is_err(ev)
    mb = MemberSpec(level="basic", discount=DiscountSpec())
    assert is_member_level(_ctx(membership=123), Specs([membership, mb]))[0] == -1
    assert is_member_level(MapContext(), Specs([membership, mb]))[0] == -1
    assert is_member_level(_ctx(membership=""), Specs([membership, mb]))[0] == -1
    for m, level, want in [("basic", "basic", 1), ("vip", "vip", 1), ("basic", "gold", -1)]:
        spec = MemberSpec(level=level, discount=DiscountSpec(name=level, rate=0.1))
        assert is_member_level(_ctx(membership=m), Specs([membership, spec]))[0] == want


@pytest.mark.parametrize("cap,expected", [(0, 100), (70, 70), (-1, 100)])
def test_discount_steps(cap, expected):
    from toulmin import OutSpec
    from . import calculate_discount, sum_discounts, cap_discount
    ctx = MapContext()
    items = []
    for spec in (DiscountSpec(rate=.8), None, DiscountSpec(fixed=50)):
        calculate_discount(ctx, Specs([_in("base-price",100),_in("discount",spec), OutSpec("item",["item"])]))
        items.append(ctx.get("item"))
    assert items[1] is None
    sum_discounts(ctx, Specs([_in("items",items),OutSpec("total",["total"]),OutSpec("applied",["applied"])]))
    assert ctx.get("total")==130 and len(ctx.get("applied"))==2
    cap_discount(ctx, Specs([_in("base-price",100),_in("total",130),_in("cap",cap),OutSpec("discount",["discount"]),OutSpec("final",["final"])]))
    assert ctx.get("discount")==expected and ctx.get("final")==100-expected
    with pytest.raises(ValueError):
        calculate_discount(ctx,Specs([_in("base-price",100),_in("discount",DiscountSpec(rate=math.nan))]))
