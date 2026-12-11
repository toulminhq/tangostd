import { describe, it, expect } from "vitest";
import { Graph, InSpec, type Context, type Specs } from "toulmin";
import { HasCoupon, HasActivePromotion, IsMemberLevel, DiscountSpec, MemberSpec, Pricer, newPricer } from "../../src/price/index.js";
import { buildPriceContext, calcDiscount } from "../../src/price/pricer.js";

const base = new InSpec({ name: "base-price", path: ["basePrice"] });
const coupons = new InSpec({ name: "coupons", path: ["coupons"] });
const promos = new InSpec({ name: "promotions", path: ["promotions"] });
const membership = new InSpec({ name: "membership", path: ["membership"] });

function couponGraph(name: string, d: DiscountSpec): Graph {
  const g = new Graph(name);
  g.rule(HasCoupon).with(base).with(coupons).with(d);
  return g;
}

describe("price pricer", () => {
  it("newPricer", () => {
    const g = new Graph("test:new-pricer");
    const cap = new DiscountSpec({ rate: 0.5 });
    const p = newPricer(g, cap);
    expect(p).toBeInstanceOf(Pricer);
    expect(p.graph).toBe(g);
    expect(p.totalCap).toBe(cap);
    expect(newPricer(new Graph("test:new-pricer-nil"), null).totalCap).toBeNull();
  });

  it("buildPriceContext", () => {
    const req = { productID: "p-1", quantity: 3, basePrice: 9.99, metadata: { reqKey: "reqVal" } };
    const pc = { user: "alice", membership: "gold", coupons: [{ code: "SAVE10", minPrice: 0 }], promotions: [{ name: "summer", active: false }], metadata: { pcKey: "pcVal" } };
    const ctx = buildPriceContext(req, pc);
    expect(ctx.get("productID")).toBe("p-1");
    expect(ctx.get("quantity")).toBe(3);
    expect(ctx.get("basePrice")).toBe(9.99);
    expect(ctx.get("user")).toBe("alice");
    expect(ctx.get("membership")).toBe("gold");
    expect(ctx.get("requestMetadata")).toEqual({ reqKey: "reqVal" });
    expect(ctx.get("coupons")).toBe(pc.coupons);
    expect(ctx.get("promotions")).toBe(pc.promotions);
    expect(ctx.get("metadata")).toEqual({ pcKey: "pcVal" });
  });

  it("calcDiscount", () => {
    const cases: [number, DiscountSpec, number][] = [
      [100, new DiscountSpec({ rate: 0.1, fixed: 5 }), 15],
      [100, new DiscountSpec({ rate: 0.5, min: 10 }), 50],
      [100, new DiscountSpec({ rate: 0.01, min: 10 }), 10],
      [100, new DiscountSpec({ rate: 0.1, max: 50 }), 10],
      [100, new DiscountSpec({ rate: 0.9, max: 20 }), 20],
      [100, new DiscountSpec({ rate: 0.2, min: 5, max: 50 }), 20],
    ];
    for (const [bp, d, want] of cases) expect(calcDiscount(bp, d)).toBe(want);
  });

  it("rate / fixed / rate with max / no discount", () => {
    const allCoupon = (code: string) => ({ coupons: [{ code, minPrice: 0 }] });
    expect(newPricer(couponGraph("test:rate", new DiscountSpec({ name: "SAVE30", rate: 0.3 }))).evaluate({ basePrice: 100000 }, allCoupon("SAVE30")).totalDiscount).toBeCloseTo(30000, 2);
    expect(newPricer(couponGraph("test:max", new DiscountSpec({ name: "BIG", rate: 0.5, max: 30000 }))).evaluate({ basePrice: 100000 }, allCoupon("BIG")).totalDiscount).toBeCloseTo(30000, 2);
    expect(newPricer(couponGraph("test:none", new DiscountSpec({ name: "X", rate: 0.1 }))).evaluate({ basePrice: 100000 }, { coupons: null }).totalDiscount).toBe(0);
    const g = new Graph("test:fixed");
    g.rule(HasActivePromotion).with(promos).with(new DiscountSpec({ name: "bf", fixed: 5000 }));
    expect(newPricer(g).evaluate({ basePrice: 100000 }, { promotions: [{ name: "bf", active: true }] }).totalDiscount).toBeCloseTo(5000, 2);
  });

  function twoRuleGraph(name: string, rate: number): Graph {
    const g = couponGraph(name, new DiscountSpec({ name: "A", rate }));
    g.rule(IsMemberLevel).with(membership).with(new MemberSpec({ level: "basic", discount: new DiscountSpec({ name: "basic", rate: rate === 0.1 ? 0.05 : 0.1 }) }));
    return g;
  }
  const memberCtx = { user: { membership: "basic" }, membership: "basic", coupons: [{ code: "A", minPrice: 0 }] };

  it("applied discounts list / total cap", () => {
    expect(newPricer(twoRuleGraph("test:list", 0.1)).evaluate({ basePrice: 100000 }, memberCtx).appliedDiscounts).toHaveLength(2);
    expect(newPricer(twoRuleGraph("test:totalcap", 0.2), new DiscountSpec({ max: 25000 })).evaluate({ basePrice: 100000 }, memberCtx).totalDiscount).toBeCloseTo(25000, 2);
  });

  it("total cap not exceeded / max not positive", () => {
    const one = { coupons: [{ code: "A", minPrice: 0 }] };
    expect(newPricer(couponGraph("test:capnotexceeded", new DiscountSpec({ name: "A", rate: 0.1 })), new DiscountSpec({ max: 50000 })).evaluate({ basePrice: 100000 }, one).totalDiscount).toBeCloseTo(10000, 2);
    expect(newPricer(couponGraph("test:capzero", new DiscountSpec({ name: "A", rate: 0.2 })), new DiscountSpec({ max: 0 })).evaluate({ basePrice: 100000 }, one).totalDiscount).toBeCloseTo(20000, 2);
  });

  it("clamped to base price", () => {
    const g = couponGraph("test:overbase", new DiscountSpec({ name: "A", fixed: 80000 }));
    g.rule(HasActivePromotion).with(promos).with(new DiscountSpec({ name: "bf", fixed: 80000 }));
    const r = newPricer(g).evaluate({ basePrice: 100000 }, { coupons: [{ code: "A", minPrice: 0 }], promotions: [{ name: "bf", active: true }] });
    expect(r.totalDiscount).toBe(100000);
    expect(r.finalPrice).toBe(0);
  });

  it("null / non-discount evidence", () => {
    const g = new Graph("test:nildiscount");
    g.rule(IsMemberLevel).with(membership).with(new MemberSpec({ level: "basic", discount: null }));
    const r = newPricer(g).evaluate({ basePrice: 100000 }, { membership: "basic" });
    expect(r.appliedDiscounts).toHaveLength(0);
    expect(r.totalDiscount).toBe(0);
    const g2 = new Graph("test:nondiscount");
    g2.rule(function nonDiscountRule(_c: Context, _s: Specs): [number, unknown] { return [1, "not-a-discount-spec"]; });
    const r2 = newPricer(g2).evaluate({ basePrice: 100000 }, {});
    expect(r2.appliedDiscounts).toHaveLength(0);
    expect(r2.totalDiscount).toBe(0);
  });

  it("graph error", () => {
    const g = new Graph("test:cycle");
    const a = g.rule(function cycleA(): [number, unknown] { return [1, null]; });
    const b = g.counter(function cycleB(): [number, unknown] { return [1, null]; });
    b.attacks(a);
    a.attacks(b);
    expect(() => newPricer(g).evaluate({ basePrice: 100000 }, {})).toThrow();
  });
});
