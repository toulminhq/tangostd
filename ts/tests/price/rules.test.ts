import { describe, it, expect } from "vitest";
import { fileURLToPath } from "node:url";
import { newContext, registryCheck, OutSpec, InSpec, type Context, type Specs } from "tangine";
import {
  Funcs, CalculateDiscount, SumDiscounts, CapDiscount, HasCoupon, IsMemberLevel, HasActivePromotion, IsAlreadyDiscounted, IsBulkOrder,
  DiscountSpec, MemberSpec, BulkOrderSpec,
} from "../../src/price/index.js";
import { discountArg, numArg } from "../../src/price/args.js";

const dir = fileURLToPath(new URL("../../src/price", import.meta.url));
type RuleFn = (ctx: Context, specs: Specs) => [number, unknown];
const inp = (name: string, value: unknown) => new InSpec({ name, value });
const path = (name: string, p: string) => new InSpec({ name, path: [p] });

/** [name, specs, want verdict, want evidence (undefined = don't check), wantErr] */
type Case = [string, Specs, number, unknown, boolean];

function run(fn: RuleFn, ctx: Context, cases: Case[]): void {
  for (const [name, specs, want, wantEv, wantErr] of cases) {
    const [got, ev] = fn(ctx, specs);
    const isErr = ev instanceof Error;
    expect({ name, got, isErr }).toEqual({ name, got: want, isErr: wantErr });
    if (!isErr && wantEv !== undefined) expect(ev, name).toBe(wantEv);
  }
}

function ctxOf(kv: Record<string, unknown>): Context {
  const ctx = newContext();
  for (const [k, v] of Object.entries(kv)) ctx.set(k, v);
  return ctx;
}

describe("price rules", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("discountArg", () => {
    const spec = new DiscountSpec({ name: "spec" });
    const lit = new DiscountSpec({ name: "literal" });
    const fromCtx = new DiscountSpec({ name: "ctx" });
    const ctx = ctxOf({ discount: fromCtx });
    expect(discountArg(ctx, [inp("discount", lit), spec])).toBe(spec);
    expect(discountArg(ctx, [inp("discount", lit)])).toBe(lit);
    expect(discountArg(ctx, [path("discount", "discount")])).toBe(fromCtx);
    expect(() => discountArg(ctx, [])).toThrow();
    expect(() => discountArg(ctx, [inp("discount", "SAVE30")])).toThrow();
    expect(() => discountArg(ctx, [inp("discount", null)])).toThrow();
  });

  it("numArg", () => {
    const n = (v: unknown): Specs => [inp("n", v)];
    expect(() => numArg(newContext(), [], "n")).toThrow();
    expect(numArg(newContext(), n(9.99), "n")).toBe(9.99);
    expect(numArg(newContext(), n(50), "n")).toBe(50);
    expect(() => numArg(newContext(), n(null), "n")).toThrow();
    expect(() => numArg(newContext(), n("5"), "n")).toThrow('price: input "n": want a number, got string');
    expect(() => numArg(newContext(), n(NaN), "n")).toThrow("NaN is not a finite number");
    expect(() => numArg(newContext(), n(Infinity), "n")).toThrow("+Inf is not a finite number");
  });

  it("non-finite", () => {
    const disc = new DiscountSpec({ name: "SAVE", rate: 0.1 });
    const coupons = [{ code: "SAVE", minPrice: 100 }];
    const ctx = newContext();
    expect(IsBulkOrder(ctx, [inp("quantity", Infinity), inp("min-quantity", 10)])[0]).toBe(-1);
    expect(IsBulkOrder(ctx, [inp("quantity", 10), inp("min-quantity", 10)])[0]).toBe(1);
    expect(HasCoupon(ctx, [inp("discount", disc), inp("base-price", NaN), inp("coupons", coupons)])[0]).toBe(-1);
    expect(HasCoupon(ctx, [inp("discount", disc), inp("base-price", Infinity), inp("coupons", coupons)])[0]).toBe(-1);
    expect(HasCoupon(ctx, [inp("discount", disc), inp("base-price", 200.0), inp("coupons", coupons)])[0]).toBe(1);
  });

  it("HasCoupon", () => {
    const db = new DiscountSpec({ name: "SAVE30", rate: 0.3 });
    const base = path("base-price", "basePrice");
    const coupons = path("coupons", "coupons");
    const saved = [{ code: "SAVE30", minPrice: 5000 }];
    run(HasCoupon, ctxOf({ basePrice: 10000.0, coupons: saved }), [
      ["typed spec meets min", [base, coupons, db], 1, db, false],
      ["discount input meets min", [base, coupons, inp("discount", db)], 1, db, false],
      ["under min", [inp("base-price", 3000), coupons, db], -1, null, false],
      ["missing discount", [base, coupons], -1, null, true],
      ["missing base-price", [coupons, db], -1, null, true],
      ["missing coupons", [base, db], -1, null, true],
    ]);
    expect(HasCoupon(ctxOf({ basePrice: "not-a-float", coupons: saved }), [base, coupons, db])[0]).toBe(-1);
    expect(HasCoupon(ctxOf({ basePrice: 10000.0, coupons: "not-a-slice" }), [base, coupons, db])[0]).toBe(-1);
    expect(HasCoupon(ctxOf({ coupons: saved }), [base, coupons, db])[0]).toBe(-1);
    for (const [bp, cs, want] of [[10000, saved, 1], [3000, saved, -1], [10000, null, -1]] as const) {
      expect(HasCoupon(ctxOf({ basePrice: bp, coupons: cs }), [base, coupons, db])[0]).toBe(want);
    }
  });

  it("IsMemberLevel", () => {
    const db = new DiscountSpec({ name: "gold", rate: 0.1 });
    const gold = path("membership", "membership");
    run(IsMemberLevel, ctxOf({ membership: "gold" }), [
      ["missing membership", [new MemberSpec({ level: "gold", discount: db })], -1, null, true],
      ["spec match", [gold, new MemberSpec({ level: "gold", discount: db })], 1, db, false],
      ["spec mismatch", [gold, new MemberSpec({ level: "vip", discount: db })], -1, null, false],
      ["empty membership", [inp("membership", ""), inp("level", "")], -1, null, false],
      ["level input with discount", [gold, inp("level", "gold"), inp("discount", db)], 1, db, false],
      ["level input without discount", [gold, inp("level", "gold")], 1, null, false],
      ["level input missing", [gold], -1, null, true],
      ["discount wrong type", [gold, inp("level", "gold"), inp("discount", "gold")], -1, null, true],
    ]);
    const mb = new MemberSpec({ level: "basic", discount: new DiscountSpec() });
    expect(IsMemberLevel(ctxOf({ membership: 123 }), [gold, mb])[0]).toBe(-1);
    expect(IsMemberLevel(newContext(), [gold, mb])[0]).toBe(-1);
    expect(IsMemberLevel(ctxOf({ membership: "" }), [gold, mb])[0]).toBe(-1);
    for (const [m, l, want] of [["basic", "basic", 1], ["vip", "vip", 1], ["basic", "gold", -1]] as const) {
      const spec = new MemberSpec({ level: l, discount: new DiscountSpec({ name: l, rate: 0.1 }) });
      expect(IsMemberLevel(ctxOf({ membership: m }), [gold, spec])[0]).toBe(want);
    }
  });

  it("HasActivePromotion", () => {
    const db = new DiscountSpec({ name: "blackfriday", fixed: 5000 });
    const promos = path("promotions", "promotions");
    run(HasActivePromotion, ctxOf({ promotions: [{ name: "summer", active: false }, { name: "blackfriday", active: true }] }), [
      ["typed spec active", [promos, db], 1, db, false],
      ["discount input active", [promos, inp("discount", db)], 1, db, false],
      ["not active", [promos, new DiscountSpec({ name: "summer" })], -1, null, false],
      ["missing discount", [promos], -1, null, true],
      ["missing promotions", [db], -1, null, true],
    ]);
    expect(HasActivePromotion(ctxOf({ promotions: "not-a-slice" }), [promos, db])[0]).toBe(-1);
    expect(HasActivePromotion(newContext(), [promos, db])[0]).toBe(-1);
    const cases: [unknown, number][] = [
      [[{ name: "blackfriday", active: true }], 1],
      [[{ name: "blackfriday", active: false }], -1],
      [[{ name: "summer", active: true }], -1],
      [null, -1],
    ];
    for (const [ps, want] of cases) expect(HasActivePromotion(ctxOf({ promotions: ps }), [promos, db])[0]).toBe(want);
  });

  it("IsAlreadyDiscounted", () => {
    const meta = (m: unknown): Specs => [inp("request-metadata", m)];
    const fromCtx: Specs = [path("request-metadata", "requestMetadata")];
    run(IsAlreadyDiscounted, ctxOf({ requestMetadata: { discounted: true } }), [
      ["discounted from ctx path", fromCtx, 1, null, false],
      ["no key", meta({}), -1, null, false],
      // Go typed nil map gives -1 without error; TS null is Go's untyped nil, an input error.
      ["null map", meta(null), -1, null, true],
      ["non-bool value", meta({ discounted: "yes" }), -1, null, false],
      ["missing", [], -1, null, true],
      ["wrong type", meta("not-a-map"), -1, null, true],
    ]);
    run(IsAlreadyDiscounted, ctxOf({ requestMetadata: "not-a-map" }), [["metadata wrong type", fromCtx, -1, null, true]]);
    expect(IsAlreadyDiscounted(newContext(), fromCtx)[0]).toBe(-1);
    expect(IsAlreadyDiscounted(ctxOf({ requestMetadata: {} }), fromCtx)[0]).toBe(-1);
  });

  it("IsBulkOrder", () => {
    const qty = inp("quantity", 50);
    run(IsBulkOrder, ctxOf({ quantity: 100 }), [
      ["missing quantity", [new BulkOrderSpec(10)], -1, null, true],
      ["non-numeric quantity", [inp("quantity", "many"), new BulkOrderSpec(10)], -1, null, true],
      ["spec above", [qty, new BulkOrderSpec(10)], 1, null, false],
      ["spec equal", [qty, new BulkOrderSpec(50)], 1, null, false],
      ["spec below", [qty, new BulkOrderSpec(51)], -1, null, false],
      ["min-quantity input above", [qty, inp("min-quantity", 50)], 1, null, false],
      ["min-quantity input below", [qty, inp("min-quantity", 100)], -1, null, false],
      ["min-quantity input missing", [qty], -1, null, true],
      ["quantity from ctx path", [path("quantity", "quantity"), new BulkOrderSpec(100)], 1, null, false],
    ]);
    const q = path("quantity", "quantity");
    expect(IsBulkOrder(ctxOf({ quantity: "not-an-int" }), [q, new BulkOrderSpec(50)])[0]).toBe(-1);
    expect(IsBulkOrder(newContext(), [q, new BulkOrderSpec(50)])[0]).toBe(-1);
    for (const [n, min, want] of [[100, 50, 1], [50, 50, 1], [10, 50, -1]]) {
      expect(IsBulkOrder(ctxOf({ quantity: n }), [q, new BulkOrderSpec(min)])[0]).toBe(want);
    }
  });

  it("specs", () => {
    expect(new DiscountSpec().specName()).toBe("DiscountSpec");
    expect(() => new DiscountSpec({ rate: -0.1 }).validate()).toThrow("DiscountSpec: Rate must be between 0 and 1, got -0.100000");
    expect(() => new DiscountSpec({ rate: 1.1 }).validate()).toThrow();
    expect(() => new DiscountSpec({ rate: 0.5, fixed: -1 }).validate()).toThrow("Fixed must be non-negative");
    expect(() => new DiscountSpec({ rate: 0.5, fixed: 5 }).validate()).not.toThrow();
    expect(new MemberSpec().specName()).toBe("MemberSpec");
    expect(() => new MemberSpec().validate()).toThrow("MemberSpec: Level must not be empty");
    expect(() => new MemberSpec({ level: "gold" }).validate()).not.toThrow();
    expect(new BulkOrderSpec().specName()).toBe("BulkOrderSpec");
    expect(() => new BulkOrderSpec(0).validate()).toThrow("BulkOrderSpec: MinQuantity must be positive, got 0");
    expect(() => new BulkOrderSpec(-1).validate()).toThrow();
    expect(() => new BulkOrderSpec(5).validate()).not.toThrow();
  });
});

it("calculates, clears, sums and caps discounts", () => {
  const ctx = newContext();
  const out = (name: string) => new OutSpec({ name, path: [name] });
  const base = inp("base-price", 100);
  const spec = new DiscountSpec({ rate: .2, fixed: 5, max: 22 });
  CalculateDiscount(ctx, [base, inp("discount", spec), out("item")]);
  const first = ctx.get("item");
  expect(first).toEqual({ amount: 22, discount: spec });
  CalculateDiscount(ctx, [base, inp("discount", null), out("item")]);
  expect(ctx.get("item")).toBeNull();
  SumDiscounts(ctx, [inp("items", [first, null, first]), out("total"), out("applied")]);
  expect(ctx.get("total")).toBe(44);
  expect(ctx.get("applied")).toEqual([spec, spec]);
  CapDiscount(ctx, [base, path("total", "total"), inp("cap", 30), out("final"), out("discount")]);
  expect(ctx.get("final")).toBe(70);
  expect(ctx.get("discount")).toBe(30);
  CapDiscount(ctx, [base, inp("total", 110), inp("cap", 0), out("final")]);
  expect(ctx.get("final")).toBe(0);
  expect(() => CalculateDiscount(ctx, [base, inp("discount", new DiscountSpec({ rate: NaN }))])).toThrow();
  expect(() => SumDiscounts(ctx, [inp("items", [false])])).toThrow();
});
