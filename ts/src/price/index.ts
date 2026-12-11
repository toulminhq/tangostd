import { arg, findSpec, optArg, FuncKind, type Context, type Registry, type Specs } from "toulmin";
import { tMap, tString } from "../internal/check.js";
import { discountArg, numArg, tDiscount } from "./args.js";
import { BulkOrderSpec, MemberSpec, type DiscountSpec } from "./specs.js";
import { tCoupons, tPromotions } from "./types.js";

export { DiscountSpec, MemberSpec, BulkOrderSpec } from "./specs.js";
export type { Coupon, Promotion } from "./types.js";
export { Pricer, newPricer, type PurchaseRequest, type PriceContext, type PriceResult } from "./pricer.js";

/**
 * HasCoupon is a rule: +1 with the discount as evidence when some coupon's
 * minPrice is at or below base-price, -1 otherwise. The discount is a typed
 * DiscountSpec when one is attached (타입 Spec DiscountSpec로도 받는다),
 * else the discount input. A missing or mistyped input is -1 with the input
 * error as evidence.
 */
export function HasCoupon(ctx: Context, specs: Specs): [number, unknown] {
  let db: DiscountSpec, bp: number, coupons: { minPrice: number }[];
  try {
    db = discountArg(ctx, specs);
    bp = numArg(ctx, specs, "base-price");
    coupons = arg(ctx, specs, "coupons", tCoupons);
  } catch (e) {
    return [-1, e];
  }
  for (const c of coupons) {
    if (bp >= c.minPrice) return [1, db];
  }
  return [-1, null];
}

/**
 * IsMemberLevel is a rule: +1 with the level's discount as evidence when
 * membership is non-empty and equals the wanted level, -1 otherwise. The
 * level and discount are a typed MemberSpec's level and discount when one
 * is attached (타입 Spec MemberSpec로도 받는다), else the level input and
 * the optional discount input. A missing or mistyped input is -1 with the
 * input error as evidence.
 */
export function IsMemberLevel(ctx: Context, specs: Specs): [number, unknown] {
  let membership: string, level: string, discount: DiscountSpec | null;
  try {
    membership = arg(ctx, specs, "membership", tString);
    const mb = findSpec(specs, "MemberSpec");
    if (mb instanceof MemberSpec) {
      level = mb.level;
      discount = mb.discount;
    } else {
      level = arg(ctx, specs, "level", tString);
      discount = optArg(ctx, specs, "discount", tDiscount);
    }
  } catch (e) {
    return [-1, e];
  }
  if (membership === "" || membership !== level) return [-1, null];
  return [1, discount];
}

/**
 * HasActivePromotion is a rule: +1 with the discount as evidence when
 * promotions holds an active promotion named like the discount, -1
 * otherwise. The discount is a typed DiscountSpec when one is attached
 * (타입 Spec DiscountSpec로도 받는다), else the discount input. A missing or
 * mistyped input is -1 with the input error as evidence.
 */
export function HasActivePromotion(ctx: Context, specs: Specs): [number, unknown] {
  let db: DiscountSpec, promotions: { name: string; active: boolean }[];
  try {
    db = discountArg(ctx, specs);
    promotions = arg(ctx, specs, "promotions", tPromotions);
  } catch (e) {
    return [-1, e];
  }
  for (const p of promotions) {
    if (p.name === db.name && p.active) return [1, db];
  }
  return [-1, null];
}

/**
 * IsAlreadyDiscounted is a rule: +1 when request-metadata["discounted"] is
 * true, -1 otherwise (no key or a non-boolean value count as not
 * discounted). A missing, null or mistyped input is -1 with the input error
 * as evidence.
 */
export function IsAlreadyDiscounted(ctx: Context, specs: Specs): [number, unknown] {
  let meta: Record<string, unknown>;
  try {
    meta = arg(ctx, specs, "request-metadata", tMap);
  } catch (e) {
    return [-1, e];
  }
  if (meta.discounted !== true) return [-1, null];
  return [1, null];
}

/**
 * IsBulkOrder is a rule: +1 when quantity is at or above the minimum
 * quantity, -1 otherwise. The minimum is the minQuantity of a typed
 * BulkOrderSpec when one is attached (타입 Spec BulkOrderSpec로도 받는다),
 * else the min-quantity input. A missing or mistyped input is -1 with the
 * input error as evidence.
 */
export function IsBulkOrder(ctx: Context, specs: Specs): [number, unknown] {
  let q: number, minQty: number;
  try {
    q = numArg(ctx, specs, "quantity");
    const bs = findSpec(specs, "BulkOrderSpec");
    minQty = bs instanceof BulkOrderSpec ? bs.minQuantity : numArg(ctx, specs, "min-quantity");
  } catch (e) {
    return [-1, e];
  }
  if (q < minQty) return [-1, null];
  return [1, null];
}

const rule = FuncKind.Rule;

/**
 * Funcs lists the functions TANGO documents may call from this package.
 * discount is also taken from a typed DiscountSpec, level and discount from
 * a typed MemberSpec, min-quantity from a typed BulkOrderSpec, when one is
 * attached.
 */
export const Funcs: Registry = {
  HasCoupon: { fn: HasCoupon, kind: rule, usage: `
in:
  base-price: float64
  coupons: "[]Coupon"
  discount: "*DiscountSpec"
` },
  IsMemberLevel: { fn: IsMemberLevel, kind: rule, usage: `
in:
  membership: string
  level: string
  discount: "*DiscountSpec"
` },
  HasActivePromotion: { fn: HasActivePromotion, kind: rule, usage: `
in:
  promotions: "[]Promotion"
  discount: "*DiscountSpec"
` },
  IsAlreadyDiscounted: { fn: IsAlreadyDiscounted, kind: rule, usage: `
in:
  request-metadata: map[string]any
` },
  IsBulkOrder: { fn: IsBulkOrder, kind: rule, usage: `
in:
  quantity: int64
  min-quantity: int64
` },
};
