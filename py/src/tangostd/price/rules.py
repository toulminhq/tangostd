from __future__ import annotations

from typing import Any

from toulmin import Context, Specs, arg, opt_arg

from .discount_arg import _discount_arg
from .list_arg import _list_arg
from .model import BulkOrderSpec, Coupon, DiscountSpec, MemberSpec, Promotion
from .num_arg import _num_arg

_INPUT_ERRORS = (ValueError, TypeError)


def has_active_promotion(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go HasActivePromotion): promotions에 할인 이름과 같은 활성 프로모션이 있으면
    +1(근거 할인), 아니면 -1. 할인은 붙은 DiscountSpec, 없으면 discount 입력.
    입력 오류는 -1과 오류."""
    try:
        db = _discount_arg(ctx, specs)
        promotions = _list_arg(ctx, specs, "promotions", Promotion)
    except _INPUT_ERRORS as e:
        return -1, e
    for p in promotions:
        if p.name == db.name and p.active:
            return 1, db
    return -1, None


def has_coupon(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go HasCoupon): min_price가 base-price 이하인 쿠폰이 있으면 +1(근거 할인),
    아니면 -1. 할인은 붙은 DiscountSpec, 없으면 discount 입력. 입력 오류는 -1과 오류."""
    try:
        db = _discount_arg(ctx, specs)
        bp = _num_arg(ctx, specs, "base-price")
        coupons = _list_arg(ctx, specs, "coupons", Coupon)
    except _INPUT_ERRORS as e:
        return -1, e
    for c in coupons:
        if bp >= c.min_price:
            return 1, db
    return -1, None


def is_already_discounted(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsAlreadyDiscounted): request-metadata["discounted"]가 True면 +1
    (키 없음·bool 아님은 -1). 없거나 None이거나 형이 틀리면 -1과 입력 오류."""
    try:
        meta = arg(ctx, specs, "request-metadata", dict)
    except _INPUT_ERRORS as e:
        return -1, e
    if meta.get("discounted") is not True:
        return -1, None
    return 1, None


def is_bulk_order(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsBulkOrder): quantity가 최소 수량 이상이면 +1, 아니면 -1. 최소 수량은
    붙은 BulkOrderSpec의 min_quantity, 없으면 min-quantity 입력. 입력 오류는 -1과 오류."""
    try:
        q = _num_arg(ctx, specs, "quantity")
        bs = specs.find("BulkOrderSpec")
        if isinstance(bs, BulkOrderSpec):
            min_qty = float(bs.min_quantity)
        else:
            min_qty = _num_arg(ctx, specs, "min-quantity")
    except _INPUT_ERRORS as e:
        return -1, e
    if q < min_qty:
        return -1, None
    return 1, None


def is_member_level(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsMemberLevel): membership이 비어 있지 않고 기준 등급과 같으면 +1(근거는
    그 등급의 할인, None일 수 있음), 아니면 -1. 등급·할인은 붙은 MemberSpec, 없으면
    level 입력과 선택 discount 입력. 입력 오류는 -1과 오류."""
    try:
        membership = arg(ctx, specs, "membership", str)
        mb = specs.find("MemberSpec")
        if isinstance(mb, MemberSpec):
            level, discount = mb.level, mb.discount
        else:
            level = arg(ctx, specs, "level", str)
            discount = opt_arg(ctx, specs, "discount", DiscountSpec)
    except _INPUT_ERRORS as e:
        return -1, e
    if membership == "" or membership != level:
        return -1, None
    return 1, discount
