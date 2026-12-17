import math

from toulmin import Context, Specs, arg

from .calc_discount import _calc_discount
from .discount_arg import _discount_arg
from .model import DiscountSpec
from .num_arg import _num_arg


def calculate_discount(ctx: Context, specs: Specs) -> None:
    base = _num_arg(ctx, specs, "base-price")
    if base < 0:
        raise ValueError("negative base price")
    discount, present = specs.get(ctx, "discount")
    if present and discount is None:
        specs.set(ctx, "item", None)
        return
    spec = _discount_arg(ctx, specs)
    spec.validate()
    amount = _calc_discount(base, spec)
    if not math.isfinite(amount):
        raise ValueError("non-finite discount")
    specs.set(ctx, "item", {"discount": spec, "amount": amount})


def sum_discounts(ctx: Context, specs: Specs) -> None:
    applied = []
    total = 0.0
    for line in arg(ctx, specs, "items", list):
        if line is None:
            continue
        if not isinstance(line, dict) or not isinstance(line.get("discount"), DiscountSpec):
            raise ValueError("invalid discount item")
        amount = line.get("amount")
        if type(amount) not in (float, int) or amount < 0 or not math.isfinite(total + amount):
            raise ValueError("invalid discount amount")
        total += amount
        applied.append(line["discount"])
    specs.set(ctx, "applied", applied)
    specs.set(ctx, "total", total)


def cap_discount(ctx: Context, specs: Specs) -> None:
    base = _num_arg(ctx, specs, "base-price")
    total = _num_arg(ctx, specs, "total")
    limit = _num_arg(ctx, specs, "cap")
    if base < 0 or total < 0:
        raise ValueError("negative price or total")
    amount = min(base, total, limit) if limit > 0 else min(base, total)
    specs.set(ctx, "discount", amount)
    specs.set(ctx, "final", base - amount)
