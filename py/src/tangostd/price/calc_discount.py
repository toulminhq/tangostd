from __future__ import annotations

from .model import DiscountSpec


def _calc_discount(base_price: float, db: DiscountSpec) -> float:
    """할인액 = base_price*rate + fixed를 min·max(0이면 무시)로 자른다(Go calcDiscount)."""
    d = base_price * db.rate + db.fixed
    if db.min > 0 and d < db.min:
        d = db.min
    if db.max > 0 and d > db.max:
        d = db.max
    return d
