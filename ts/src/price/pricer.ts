import { newContext, type Context, type Graph, type TraceEntry } from "toulmin";
import { DiscountSpec } from "./specs.js";
import type { Coupon, Promotion } from "./types.js";

/** PurchaseRequest represents a purchase to be evaluated for discounts. */
export interface PurchaseRequest {
  productID?: string;
  quantity?: number;
  basePrice: number;
  metadata?: Record<string, unknown> | null;
}

/** PriceContext holds per-request facts for price evaluation. */
export interface PriceContext {
  user?: unknown;
  membership?: string;
  coupons?: Coupon[] | null;
  promotions?: Promotion[] | null;
  metadata?: Record<string, unknown> | null;
}

/** PriceResult holds the price evaluation result. */
export interface PriceResult {
  basePrice: number;
  totalDiscount: number;
  finalPrice: number;
  appliedDiscounts: DiscountSpec[];
  trace: TraceEntry[];
}

/** buildPriceContext converts a PurchaseRequest and PriceContext into a toulmin Context. */
export function buildPriceContext(req: PurchaseRequest, pc: PriceContext): Context {
  const ctx = newContext();
  ctx.set("productID", req.productID ?? "");
  ctx.set("quantity", req.quantity ?? 0);
  ctx.set("basePrice", req.basePrice);
  ctx.set("requestMetadata", req.metadata ?? null);
  ctx.set("user", pc.user ?? null);
  ctx.set("membership", pc.membership ?? "");
  ctx.set("coupons", pc.coupons ?? null);
  ctx.set("promotions", pc.promotions ?? null);
  ctx.set("metadata", pc.metadata ?? null);
  return ctx;
}

/** calcDiscount computes the discount for a single DiscountSpec. */
export function calcDiscount(basePrice: number, db: DiscountSpec): number {
  let d = basePrice * db.rate + db.fixed;
  if (db.min > 0 && d < db.min) d = db.min;
  if (db.max > 0 && d > db.max) d = db.max;
  return d;
}

/** Pricer evaluates discount rules and computes the final price. */
export class Pricer {
  readonly graph: Graph;
  readonly totalCap: DiscountSpec | null;

  constructor(g: Graph, totalCap: DiscountSpec | null = null) {
    this.graph = g;
    this.totalCap = totalCap;
  }

  /** evaluate runs the discount graph and computes the final price. Throws on a graph error. */
  evaluate(req: PurchaseRequest, pctx: PriceContext): PriceResult {
    const results = this.graph.evaluate(buildPriceContext(req, pctx), { trace: true });
    const applied: DiscountSpec[] = [];
    const allTrace: TraceEntry[] = [];
    let totalDiscount = 0;
    for (const r of results) {
      if (r.trace && r.trace.length > 0) allTrace.push(...r.trace);
      if (r.verdict <= 0 || !(r.evidence instanceof DiscountSpec)) continue;
      totalDiscount += calcDiscount(req.basePrice, r.evidence);
      applied.push(r.evidence);
    }
    if (this.totalCap !== null && this.totalCap.max > 0 && totalDiscount > this.totalCap.max) {
      totalDiscount = this.totalCap.max;
    }
    if (totalDiscount > req.basePrice) totalDiscount = req.basePrice;
    return {
      basePrice: req.basePrice,
      totalDiscount,
      finalPrice: req.basePrice - totalDiscount,
      appliedDiscounts: applied,
      trace: allTrace,
    };
  }
}

/** newPricer creates a Pricer. totalCap is optional (null for no cap). */
export function newPricer(g: Graph, totalCap: DiscountSpec | null = null): Pricer {
  return new Pricer(g, totalCap);
}
