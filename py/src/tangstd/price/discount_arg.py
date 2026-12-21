from __future__ import annotations

from tangine import Context, Specs, arg

from .model import DiscountSpec


def _discount_arg(ctx: Context, specs: Specs) -> DiscountSpec:
    """붙은 DiscountSpec Spec, 없으면 discount 입력을 돌려준다(Go discountArg).
    없거나 None이거나 형이 틀리면 오류."""
    db = specs.find("DiscountSpec")
    if isinstance(db, DiscountSpec):
        return db
    return arg(ctx, specs, "discount", DiscountSpec)
