// Ports of the Go per-rule tests (TestEquals ... TestIsNotTrue, TestIsInArray,
// TestNilSpoof, TestNonFinite, TestNullValue). Each Not* rule is checked as
// the exact negation of its positive rule, as the Go tables are.
import { describe, it, expect } from "vitest";
import { CtxRef, InSpec, newContext, newStringListSpec, type Context, type Specs } from "toulmin";
import * as x from "../../src/expression/index.js";

type Rule = (ctx: Context, specs: Specs) => [number, unknown];
const inV = (name: string, value: unknown) => new InSpec({ name, value });
const inP = (name: string, ...path: string[]) => new InSpec({ name, path });
const ref = (...p: string[]) => new CtxRef(p);

function baseCtx(): Context {
  const ctx = newContext();
  ctx.set("score", 700);
  ctx.set("grade", "VIP");
  ctx.set("flag", true);
  ctx.set("blank", "");
  ctx.set("grades", newStringListSpec("grades", ["VIP"]));
  return ctx;
}

function check(rule: Rule, ctx: Context, name: string, specs: Specs, want: number) {
  const [v, ev] = rule(ctx, specs);
  expect(v, name).toBe(want);
  expect(ev, name).toMatchObject({ where: "value" });
}

describe("expression rules", () => {
  it("numeric comparisons and their negations", () => {
    const ctx = baseCtx();
    // value spec, target spec, [GT, LT, AtLeast, AtMost]
    const cases: [string, Specs, [number, number, number, number]][] = [
      ["701 vs 700", [inV("value", 701), inV("target", 700)], [1, -1, 1, -1]],
      ["699 vs 700", [inV("value", 699), inV("target", 700)], [-1, 1, -1, 1]],
      ["boundary equal", [inV("value", 700), inV("target", 700)], [-1, -1, 1, 1]],
      ["float vs int", [inV("value", 700.5), inV("target", 700)], [1, -1, 1, -1]],
      ["numeric string high", [inV("value", "701"), inV("target", "700")], [1, -1, 1, -1]],
      ["numeric string low", [inV("value", "699"), inV("target", "700")], [-1, 1, -1, 1]],
      ["missing value", [inV("target", 700)], [-1, -1, -1, -1]],
      ["absent ctx path", [inP("value", "nope"), inV("target", 700)], [-1, -1, -1, -1]],
      ["missing target", [inV("value", 1)], [-1, -1, -1, -1]],
      ["not a number", [inV("value", "abc"), inV("target", 700)], [-1, -1, -1, -1]],
      ["bool", [inV("value", true), inV("target", 700)], [-1, -1, -1, -1]],
      ["ctx path", [inP("value", "score"), inV("target", 700)], [-1, -1, 1, 1]],
      ["ctx ref vs 699", [inV("value", ref("score")), inV("target", "699")], [1, -1, 1, -1]],
      ["ctx ref vs 701", [inV("value", ref("score")), inV("target", "701")], [-1, 1, -1, 1]],
    ];
    const rules: [Rule, Rule][] = [
      [x.IsGreaterThan, x.IsNotGreaterThan], [x.IsLessThan, x.IsNotLessThan],
      [x.IsAtLeast, x.IsNotAtLeast], [x.IsAtMost, x.IsNotAtMost],
    ];
    for (const [name, specs, wants] of cases) {
      rules.forEach(([pos, neg], i) => {
        check(pos, ctx, `${pos.name} ${name}`, specs, wants[i]);
        check(neg, ctx, `${neg.name} ${name}`, specs, -wants[i]);
      });
    }
  });

  it("Equals / NotEquals", () => {
    const ctx = baseCtx();
    const cases: [string, Specs, number][] = [
      ["holds", [inV("value", "VIP"), inV("target", "VIP")], 1],
      ["fails", [inV("value", "VIP"), inV("target", "GOLD")], -1],
      ["case sensitive", [inV("value", "vip"), inV("target", "VIP")], -1],
      ["empty strings", [inV("value", ""), inV("target", "")], 1],
      ["missing value", [inV("target", "VIP")], -1],
      ["absent ctx path", [inP("value", "nope"), inV("target", "VIP")], -1],
      ["nil equals nothing", [inV("value", null)], -1],
      ["int64 vs string", [inV("value", 5), inV("target", "5")], 1],
      ["bool vs string", [inV("value", true), inV("target", "true")], 1],
      ["float vs int", [inV("value", 5.0), inV("target", 5)], 1],
      ["ctx path", [inP("value", "grade"), inV("target", "VIP")], 1],
      ["ctx ref both sides", [inV("value", ref("grade")), inV("target", ref("grade"))], 1],
    ];
    for (const [name, specs, want] of cases) {
      check(x.Equals, ctx, name, specs, want);
      check(x.NotEquals, ctx, name, specs, -want);
    }
  });

  it("EqualsIgnoreCase / NotEqualsIgnoreCase", () => {
    const ctx = newContext();
    ctx.set("email", "Person@Gmail.com");
    const cases: [string, Specs, number][] = [
      ["same case", [inV("value", "a@b.c"), inV("target", "a@b.c")], 1],
      ["different case", [inV("value", "A@B.C"), inV("target", "a@b.c")], 1],
      ["unicode fold", [inV("value", "ΣΑΣ"), inV("target", "σας")], 1],
      ["different text", [inV("value", "a@b.c"), inV("target", "x@b.c")], -1],
      ["whitespace not trimmed", [inV("value", " a@b.c"), inV("target", "a@b.c")], -1],
      ["empty strings", [inV("value", ""), inV("target", "")], 1],
      ["missing value", [inV("target", "a")], -1],
      ["nil equals nothing", [inV("value", null)], -1],
      ["bool vs string", [inV("value", true), inV("target", "TRUE")], 1],
      ["ctx path", [inP("value", "email"), inV("target", "person@gmail.com")], 1],
    ];
    for (const [name, specs, want] of cases) {
      check(x.EqualsIgnoreCase, ctx, name, specs, want);
      check(x.NotEqualsIgnoreCase, ctx, name, specs, -want);
    }
    const [, ev] = x.NotEqualsIgnoreCase(ctx, [inV("value", "A"), inV("target", "a")]);
    expect((ev as { expected: string }).expected).toBe("equals ignoring case a");
  });

  it("IsEmpty / IsNotEmpty", () => {
    const ctx = baseCtx();
    const cases: [string, Specs, number][] = [
      ["empty string", [inV("value", "")], 1],
      ["text", [inV("value", "x")], -1],
      ["nil", [inV("value", null)], 1],
      ["zero is not empty", [inV("value", 0)], -1],
      ["space is not empty", [inV("value", " ")], -1],
      ["missing value", [], 1],
      ["absent ctx path", [inP("value", "nope")], 1],
      ["false is not empty", [inV("value", false)], -1],
      ["ctx path", [inP("value", "grade")], -1],
      ["ctx ref absent", [inV("value", ref("nope"))], 1],
      ["ctx ref empty", [inV("value", ref("blank"))], 1],
    ];
    for (const [name, specs, want] of cases) {
      check(x.IsEmpty, ctx, name, specs, want);
      check(x.IsNotEmpty, ctx, name, specs, -want);
    }
  });

  it("IsIn / IsNotIn", () => {
    const ctx = baseCtx();
    const spec = () => newStringListSpec("grades", ["VIP", "a,b", " GOLD"]);
    const cases: [string, Specs, number][] = [
      ["comma list holds", [inV("value", "GOLD"), inV("list", "VIP, GOLD")], 1],
      ["comma list fails", [inV("value", "SILVER"), inV("list", "VIP, GOLD")], -1],
      ["comma list trims spaces", [inV("value", "GOLD"), inV("list", " VIP ,  GOLD ")], 1],
      ["list spec exact", [inV("value", "a,b"), inV("list", spec())], 1],
      ["list spec does not split", [inV("value", "a"), inV("list", spec())], -1],
      ["list spec does not trim", [inV("value", "GOLD"), inV("list", spec())], -1],
      ["list spec case sensitive", [inV("value", "vip"), inV("list", spec())], -1],
      ["missing value", [inV("list", "VIP")], -1],
      ["absent ctx path", [inP("value", "nope"), inV("list", "VIP")], -1],
      ["missing list", [inV("value", "VIP")], -1],
      ["int64 in string list", [inV("value", 2), inV("list", "1, 2, 3")], 1],
      ["ctx path", [inP("value", "grade"), inV("list", spec())], 1],
      ["ctx ref list", [inV("value", "VIP"), inV("list", ref("grades"))], 1],
    ];
    for (const [name, specs, want] of cases) {
      check(x.IsIn, ctx, name, specs, want);
      check(x.IsNotIn, ctx, name, specs, -want);
    }
  });

  it("IsIn with arrays (TestIsInArray; Go []string and []any are both TS arrays, json.Number case dropped)", () => {
    const ctx = newContext();
    ctx.set("grade", "GOLD");
    ctx.set("allowed", ["VIP", "GOLD"]);
    const cases: [string, Specs, number][] = [
      ["holds", [inV("value", "GOLD"), inV("list", ["VIP", "GOLD"])], 1],
      ["fails", [inV("value", "SILVER"), inV("list", ["VIP", "GOLD"])], -1],
      ["int64 in string elements", [inV("value", 2), inV("list", ["1", "2"])], 1],
      ["string in int64 elements", [inV("value", "2"), inV("list", [1, 2])], 1],
      ["other number", [inV("value", 3), inV("list", [1, "2"])], -1],
      ["element not trimmed", [inV("value", "GOLD"), inV("list", [" GOLD"])], -1],
      ["element not split", [inV("value", "a"), inV("list", ["a,b"])], -1],
      ["comma element exact", [inV("value", "a,b"), inV("list", ["a,b"])], 1],
      ["case sensitive", [inV("value", "gold"), inV("list", ["GOLD"])], -1],
      ["bool element", [inV("value", true), inV("list", ["true"])], 1],
      ["empty", [inV("value", "GOLD"), inV("list", [])], -1],
      ["nil list", [inV("value", "GOLD"), inV("list", null)], -1],
      ["missing value", [inV("list", ["GOLD"])], -1],
      ["nil value never a member", [inV("value", null), inV("list", [null])], -1],
      ["nil value vs strings", [inV("value", null), inV("list", ["", "GOLD"])], -1],
      ["empty value, empty list", [inV("value", ""), inV("list", [])], -1],
      ["ctx path value, ctx ref array", [inP("value", "grade"), inV("list", ref("allowed"))], 1],
      ["comma string still works", [inV("value", "GOLD"), inV("list", "VIP, GOLD")], 1],
    ];
    for (const [name, specs, want] of cases) {
      check(x.IsIn, ctx, name, specs, want);
      check(x.IsNotIn, ctx, name, specs, -want);
    }
  });

  it("IsTrue / IsNotTrue", () => {
    const ctx = baseCtx();
    const cases: [string, Specs, number][] = [
      ["bool true", [inV("value", true)], 1],
      ["bool false", [inV("value", false)], -1],
      ["string true", [inV("value", "true")], 1],
      ["case sensitive", [inV("value", "True")], -1],
      ["missing value", [], -1],
      ["absent ctx path", [inP("value", "nope")], -1],
      ["int64 1", [inV("value", 1)], -1],
      ["ctx path", [inP("value", "flag")], 1],
      ["ctx ref", [inV("value", ref("flag"))], 1],
      ["absent ctx ref", [inV("value", ref("nope"))], -1],
    ];
    for (const [name, specs, want] of cases) {
      check(x.IsTrue, ctx, name, specs, want);
      check(x.IsNotTrue, ctx, name, specs, -want);
    }
  });

  it("nil spoof (Go typed-nil cases collapse to null; pointer-identity case dropped)", () => {
    const ctx = newContext();
    const cases: [string, Rule, Specs, number][] = [
      ["Equals: both nil", x.Equals, [inV("value", null), inV("target", null)], -1],
      ["Equals: missing owner vs missing user", x.Equals, [inP("value", "owner"), inP("target", "user")], -1],
      ["Equals: \"<nil>\" vs nil", x.Equals, [inV("value", "<nil>"), inV("target", null)], -1],
      ["Equals: \"<nil>\" vs undefined", x.Equals, [inV("value", "<nil>"), inV("target", undefined)], -1],
      ["Equals: normal values", x.Equals, [inV("value", 7), inV("target", "7")], 1],
      ["EqualsIgnoreCase: \"<NIL>\" vs nil", x.EqualsIgnoreCase, [inV("value", "<NIL>"), inV("target", null)], -1],
      ["EqualsIgnoreCase: normal", x.EqualsIgnoreCase, [inV("value", "A@X.test"), inV("target", "a@x.TEST")], 1],
      ["NotEquals: \"<nil>\" vs nil", x.NotEquals, [inV("value", "<nil>"), inV("target", null)], 1],
      ["IsNotEmpty: nil", x.IsNotEmpty, [inV("value", null)], -1],
      ["IsNotEmpty: empty slice", x.IsNotEmpty, [inV("value", [])], -1],
      ["IsNotEmpty: empty map", x.IsNotEmpty, [inV("value", {})], -1],
      ["IsNotEmpty: slice with element", x.IsNotEmpty, [inV("value", ["admin"])], 1],
      ["IsNotEmpty: zero number", x.IsNotEmpty, [inV("value", 0)], 1],
      ["IsEmpty: nil", x.IsEmpty, [inV("value", null)], 1],
      ["IsEmpty: empty slice", x.IsEmpty, [inV("value", [])], 1],
      ["IsIn: nil in \"<nil>\"", x.IsIn, [inV("value", null), inV("list", "<nil>")], -1],
      ["IsIn: empty value in empty list", x.IsIn, [inV("value", ""), inV("list", "")], -1],
      ["IsIn: empty value in list with empty item", x.IsIn, [inV("value", ""), inV("list", "a, ,b")], -1],
      ["IsIn: normal member", x.IsIn, [inV("value", "b"), inV("list", "a, ,b")], 1],
    ];
    for (const [name, rule, specs, want] of cases) expect(rule(ctx, specs)[0], name).toBe(want);
  });

  it("non-finite numbers never compare", () => {
    const ctx = newContext();
    const cases: [string, Rule, Specs, number][] = [
      ["\"Inf\" > limit", x.IsGreaterThan, [inV("value", "Inf"), inV("target", 100)], -1],
      ["\"infinity\" > limit", x.IsGreaterThan, [inV("value", "infinity"), inV("target", 100)], -1],
      ["\"-Inf\" < limit", x.IsLessThan, [inV("value", "-Inf"), inV("target", 100)], -1],
      ["float NaN", x.IsAtMost, [inV("value", NaN), inV("target", 100)], -1],
      ["target +Inf", x.IsAtLeast, [inV("value", 1), inV("target", Infinity)], -1],
      ["finite holds", x.IsGreaterThan, [inV("value", "101"), inV("target", 100)], 1],
      ["finite float holds", x.IsAtMost, [inV("value", 99.5), inV("target", 100)], 1],
    ];
    for (const [name, rule, specs, want] of cases) expect(rule(ctx, specs)[0], name).toBe(want);
  });

  it("null values are absent for every operator", () => {
    const ctx = newContext();
    ctx.set("body", { password: null });
    const values: Record<string, InSpec> = {
      "null path": inP("value", "body", "password"),
      "null ref": inV("value", ref("body", "password")),
      "absent ref": inV("value", ref("body", "none")),
      "null literal": new InSpec({ name: "value" }),
      "absent ctx key": inP("value", "none"),
    };
    const target = inV("target", "");
    const list = inV("list", [null, ""]);
    const checks: [Rule, number][] = [[x.IsEmpty, 1], [x.IsNotEmpty, -1], [x.Equals, -1], [x.IsIn, -1], [x.IsTrue, -1], [x.IsNotTrue, 1]];
    for (const [name, v] of Object.entries(values)) {
      for (const [rule, want] of checks) expect(rule(ctx, [v, target, list])[0], `${name} ${rule.name}`).toBe(want);
    }
  });
});
