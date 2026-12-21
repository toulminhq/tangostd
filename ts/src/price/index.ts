import { arg, specsSet, specsGet, findSpec, optArg, FuncKind, type Context, type Registry, type Specs } from "tangine";
import { tMap, tString } from "../internal/check.js";
import { discountArg, numArg, tDiscount } from "./args.js";
import { BulkOrderSpec, MemberSpec, DiscountSpec } from "./specs.js";
import { tCoupons, tPromotions } from "./types.js";

export { DiscountSpec, MemberSpec, BulkOrderSpec } from "./specs.js";
export type { Coupon, Promotion } from "./types.js";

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

export function CalculateDiscount(ctx: Context, specs: Specs): void {
  const base = numArg(ctx, specs, "base-price");
  if (base < 0) throw new Error("price: negative base price");
  const [input, present] = specsGet(specs, ctx, "discount");
  if (present && input === null) return specsSet(specs, ctx, "item", null);
  const discount = discountArg(ctx, specs);
  discount.validate();
  let amount = base * discount.rate + discount.fixed;
  if (discount.min > 0) amount = Math.max(discount.min, amount);
  if (discount.max > 0) amount = Math.min(discount.max, amount);
  if (!Number.isFinite(amount)) throw new Error("price: non-finite discount");
  specsSet(specs, ctx, "item", { discount, amount });
}

export function SumDiscounts(ctx: Context, specs: Specs): void {
  const items = arg(ctx, specs, "items");
  if (!Array.isArray(items)) throw new Error("price: items must be a list");
  const applied: DiscountSpec[] = [];
  let total = 0;
  for (const item of items) {
    if (item === null) continue;
    if (!(item?.discount instanceof DiscountSpec) || !Number.isFinite(item.amount) ||
        item.amount < 0 || !Number.isFinite(total + item.amount)) throw new Error("price: invalid discount item");
    applied.push(item.discount);
    total += item.amount;
  }
  specsSet(specs, ctx, "applied", applied);
  specsSet(specs, ctx, "total", total);
}

export function CapDiscount(ctx: Context, specs: Specs): void {
  const base = numArg(ctx, specs, "base-price");
  const total = numArg(ctx, specs, "total");
  const cap = numArg(ctx, specs, "cap");
  if (base < 0 || total < 0) throw new Error("price: negative price or total");
  const discount = Math.min(base, total, cap > 0 ? cap : base);
  specsSet(specs, ctx, "discount", discount);
  specsSet(specs, ctx, "final", base - discount);
}

const rule = FuncKind.Rule;

/**
 * Funcs lists the functions TANGDOWN documents may call from this package.
 * discount is also taken from a typed DiscountSpec, level and discount from
 * a typed MemberSpec, min-quantity from a typed BulkOrderSpec, when one is
 * attached.
 */
export const Funcs: Registry = {
  CalculateDiscount: { fn: CalculateDiscount, kind: FuncKind.Do, usage: `
in:
  base-price: float64
  discount: "*DiscountSpec"
out:
  item: map[string]any
` },
  SumDiscounts: { fn: SumDiscounts, kind: FuncKind.Do, usage: `
in:
  items: "[]any"
out:
  total: float64
  applied: "[]*DiscountSpec"
` },
  CapDiscount: { fn: CapDiscount, kind: FuncKind.Do, usage: `
in:
  base-price: float64
  total: float64
  cap: float64
out:
  discount: float64
  final: float64
` },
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
