from tangine import FuncEntry, Registry

from .discounts import calculate_discount, sum_discounts, cap_discount
from .rules import (
    has_active_promotion, has_coupon, is_already_discounted, is_bulk_order, is_member_level,
)

# Funcs: TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수 목록.
# discount는 DiscountSpec, level·discount는 MemberSpec, min-quantity는
# BulkOrderSpec으로도 받는다.
Funcs = Registry({
    "CalculateDiscount": FuncEntry(fn=calculate_discount, usage="""
in:
  base-price: float64
  discount: "*DiscountSpec"
out:
  item: map[string]any
"""),
    "SumDiscounts": FuncEntry(fn=sum_discounts, usage="""
in:
  items: "[]any"
out:
  total: float64
  applied: "[]*DiscountSpec"
"""),
    "CapDiscount": FuncEntry(fn=cap_discount, usage="""
in:
  base-price: float64
  total: float64
  cap: float64
out:
  discount: float64
  final: float64
"""),
    "HasCoupon": FuncEntry(fn=has_coupon, usage="""
in:
  base-price: float64
  coupons: "[]Coupon"
  discount: "*DiscountSpec"
"""),
    "IsMemberLevel": FuncEntry(fn=is_member_level, usage="""
in:
  membership: string
  level: string
  discount: "*DiscountSpec"
"""),
    "HasActivePromotion": FuncEntry(fn=has_active_promotion, usage="""
in:
  promotions: "[]Promotion"
  discount: "*DiscountSpec"
"""),
    "IsAlreadyDiscounted": FuncEntry(fn=is_already_discounted, usage="""
in:
  request-metadata: map[string]any
"""),
    "IsBulkOrder": FuncEntry(fn=is_bulk_order, usage="""
in:
  quantity: int64
  min-quantity: int64
"""),
})
