import { describe, it, expect } from "vitest";
import { fileURLToPath } from "node:url";
import { Graph, InSpec, newContext, registryCheck, type Context, type Specs } from "toulmin";
import {
  AttributeSpec, Funcs, HasAttribute, IsBetaUser, IsInternalStaff, IsLegacyBrowser, IsRegion, IsUserInPercentage,
  PercentageSpec, RegionSpec, newFlags, type Flags,
} from "../../src/feature/index.js";
import { argNum, hashPercentage, specOf } from "../../src/feature/helpers.js";
import { buildFeatureContext } from "../../src/feature/flags.js";

const dir = fileURLToPath(new URL("../../src/feature", import.meta.url));
const inp = (name: string, value: unknown) => new InSpec({ name, value });
const at = (name: string, ...path: string[]) => new InSpec({ name, path });
type RuleFn = (ctx: Context, specs: Specs) => [number, unknown];

function cycleGraph(name: string): Graph {
  const cycleA: RuleFn = () => [1, null];
  const cycleB: RuleFn = () => [1, null];
  const g = new Graph(name);
  const a = g.rule(cycleA);
  const b = g.counter(cycleB);
  b.attacks(a);
  a.attacks(b);
  return g;
}

function betaGraph(name: string): Graph {
  const g = new Graph(name);
  g.rule(IsBetaUser).with(at("beta", "attributes", "beta"));
  return g;
}

function thrown(f: () => unknown): unknown {
  try { f(); } catch (e) { return e; }
  return undefined;
}

/** Flags keeps its maps private; the Register tests read them like Go's package-internal test does. */
const internals = (f: Flags) => f as unknown as { order: string[]; features: Map<string, Graph> };

describe("feature", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("argNum", () => {
    const ctx = newContext();
    const one = (v: unknown): Specs => [inp("n", v)];
    expect(argNum(ctx, one(0.25), "n")).toBe(0.25);
    expect(argNum(ctx, one(3), "n")).toBe(3);
    expect(argNum(ctx, one(7n), "n")).toBe(7);
    expect(() => argNum(ctx, one("x"), "n")).toThrow('feature: input "n": want a number, got string');
    expect(() => argNum(ctx, one(NaN), "n")).toThrow('feature: input "n": NaN is not a finite number');
    expect(() => argNum(ctx, one(-Infinity), "n")).toThrow('feature: input "n": -Inf is not a finite number');
    expect(() => argNum(ctx, [], "n")).toThrow('feature: missing input "n"');
  });

  it("non-finite", () => {
    const ctx = newContext();
    const [v, ev] = IsUserInPercentage(ctx, [inp("user-id", "u1"), inp("percentage", Infinity)]);
    expect(v).toBe(-1);
    expect(ev).toBeInstanceOf(Error);
    expect(IsUserInPercentage(ctx, [inp("user-id", "u1"), inp("percentage", 1.0)])[0]).toBe(1);
  });

  it("HasAttribute rule", () => {
    const ctx = newContext();
    const attrs = inp("attributes", { plan: "pro" });
    const value = inp("value", "pro");
    expect(HasAttribute(ctx, [attrs, new AttributeSpec({ key: "plan", value: "pro" })])).toEqual([1, null]);
    expect(HasAttribute(ctx, [new AttributeSpec({ key: "plan", value: "free" }), attrs])).toEqual([-1, null]);
    expect(HasAttribute(ctx, [attrs, inp("key", "plan"), value])).toEqual([1, null]);
    expect(HasAttribute(ctx, [attrs, inp("key", "tier"), value])).toEqual([-1, null]);
    expect(HasAttribute(ctx, [attrs, value])[1]).toBeInstanceOf(Error);
    const [v, ev] = HasAttribute(ctx, [attrs, inp("key", "plan")]);
    expect(v).toBe(-1);
    expect((ev as Error).message).toBe('feature: missing input "value"');
    expect(HasAttribute(ctx, [inp("attributes", "not-a-map"), new AttributeSpec({ key: "plan", value: "pro" })])[1]).toBeInstanceOf(Error);
  });

  for (const [name, rule, input] of [
    ["IsBetaUser", IsBetaUser, "beta"],
    ["IsInternalStaff", IsInternalStaff, "internal"],
    ["IsLegacyBrowser", IsLegacyBrowser, "legacy-browser"],
  ] as [string, RuleFn, string][]) {
    it(`${name} rule`, () => {
      const ctx = newContext();
      expect(rule(ctx, [inp(input, true)])).toEqual([1, null]);
      expect(rule(ctx, [inp(input, false)])).toEqual([-1, null]);
      expect(rule(ctx, [])).toEqual([-1, null]);
      const [v, ev] = rule(ctx, [inp(input, "yes")]);
      expect(v).toBe(-1);
      expect(ev).toBeInstanceOf(Error);
    });
  }

  for (const [name, rule, input, key] of [
    ["IsBetaUser", IsBetaUser, "beta", "beta"],
    ["IsInternalStaff", IsInternalStaff, "internal", "internal"],
    ["IsLegacyBrowser", IsLegacyBrowser, "legacy-browser", "legacy_browser"],
  ] as [string, RuleFn, string, string][]) {
    it(`${name} non-map attributes`, () => {
      const specs = [at(input, "attributes", key)];
      const ctx = newContext();
      ctx.set("attributes", "not-a-map");
      expect(rule(ctx, specs)).toEqual([-1, null]);
      ctx.set("attributes", { [key]: "yes" });
      const [v, ev] = rule(ctx, specs);
      expect(v).toBe(-1);
      expect(ev).toBeInstanceOf(Error);
    });

    it(`${name} from attributes`, () => {
      const specs = [at(input, "attributes", key)];
      for (const [attr, want] of [[{ [key]: true }, 1], [{ [key]: false }, -1], [{}, -1]] as [object, number][]) {
        const ctx = newContext();
        ctx.set("attributes", attr);
        expect(rule(ctx, specs)[0]).toBe(want);
      }
    });
  }

  it("IsRegion rule", () => {
    const ctx = newContext();
    const user = (v: unknown) => inp("user-region", v);
    const region = (v: unknown) => inp("region", v);
    expect(IsRegion(ctx, [user("KR"), new RegionSpec({ region: "KR" })])).toEqual([1, null]);
    expect(IsRegion(ctx, [new RegionSpec({ region: "KR" }), user("US"), region("US")])).toEqual([-1, null]);
    expect(IsRegion(ctx, [user("KR"), region("KR")])).toEqual([1, null]);
    expect(IsRegion(ctx, [user("US"), region("KR")])).toEqual([-1, null]);
    expect(IsRegion(ctx, [user("KR")])[1]).toBeInstanceOf(Error);
    expect(IsRegion(ctx, [user(123), new RegionSpec({ region: "KR" })])[1]).toBeInstanceOf(Error);
  });

  it("IsRegion branches", () => {
    const user = at("user-region", "region");
    let ctx = newContext();
    ctx.set("region", "KR");
    expect(IsRegion(ctx, [user])[1]).toBeInstanceOf(Error);
    ctx = newContext();
    ctx.set("region", 123);
    expect(IsRegion(ctx, [user, new RegionSpec({ region: "KR" })])[1]).toBeInstanceOf(Error);
  });

  it("IsRegion", () => {
    for (const [r, back, want] of [["KR", "KR", 1], ["US", "KR", -1]] as [string, string, number][]) {
      const ctx = newContext();
      ctx.set("region", r);
      expect(IsRegion(ctx, [at("user-region", "region"), new RegionSpec({ region: back })])[0]).toBe(want);
    }
  });

  it("IsUserInPercentage rule", () => {
    const ctx = newContext();
    const id = inp("user-id", "user-123");
    const pct = (v: unknown) => inp("percentage", v);
    const h = hashPercentage("user-123");
    expect(IsUserInPercentage(ctx, [new PercentageSpec({ percentage: 1.0 }), id])).toEqual([1, null]);
    expect(IsUserInPercentage(ctx, [id, new PercentageSpec({ percentage: 0 })])).toEqual([-1, null]);
    expect(IsUserInPercentage(ctx, [id, pct(h + 0.01)])).toEqual([1, null]);
    expect(IsUserInPercentage(ctx, [id, pct(h)])).toEqual([-1, null]);
    expect(IsUserInPercentage(ctx, [id, pct(1)])).toEqual([1, null]);
    expect(IsUserInPercentage(ctx, [id])[1]).toBeInstanceOf(Error);
    expect(IsUserInPercentage(ctx, [inp("user-id", 123), new PercentageSpec({ percentage: 1.0 })])[1]).toBeInstanceOf(Error);
  });

  it("IsUserInPercentage branches", () => {
    const id = at("user-id", "id");
    let ctx = newContext();
    ctx.set("id", "user-123");
    expect(IsUserInPercentage(ctx, [id])[1]).toBeInstanceOf(Error);
    ctx = newContext();
    ctx.set("id", 123);
    expect(IsUserInPercentage(ctx, [id, new PercentageSpec({ percentage: 1.0 })])[1]).toBeInstanceOf(Error);
  });

  it("IsUserInPercentage", () => {
    const h = hashPercentage("user-123");
    const ctx = newContext();
    ctx.set("id", "user-123");
    const id = at("user-id", "id");
    expect(IsUserInPercentage(ctx, [id, new PercentageSpec({ percentage: 1.0 })])[0]).toBe(1);
    expect(IsUserInPercentage(ctx, [id, new PercentageSpec({ percentage: 0.0 })])[0]).toBe(-1);
    const g3 = IsUserInPercentage(ctx, [id, new PercentageSpec({ percentage: h + 0.01 })])[0];
    const g4 = IsUserInPercentage(ctx, [id, new PercentageSpec({ percentage: h + 0.01 })])[0];
    expect(g3).toBe(g4);
  });

  it("sameAttr", () => {
    const ctx = newContext();
    const attrs = { tags: ["a"], meta: {}, plan: "pro", nothing: null };
    const cases: [string, string, unknown, number][] = [
      ["slice attribute vs slice", "tags", ["a"], -1],
      ["map attribute vs map", "meta", {}, -1],
      ["missing key vs nil", "absent", null, -1],
      ["present nil vs nil", "nothing", null, 1],
      ["present nil vs string", "nothing", "x", -1],
      ["different type", "plan", 1, -1],
      ["same string", "plan", "pro", 1],
    ];
    for (const [name, key, value, want] of cases) {
      const got = HasAttribute(ctx, [inp("attributes", attrs), inp("key", key), inp("value", value)])[0];
      expect({ name, got }).toEqual({ name, got: want });
    }
  });

  it("specOf", () => {
    const rs = new RegionSpec({ region: "KR" });
    const specs: Specs = [inp("user-region", "KR"), rs];
    expect(specOf(specs, RegionSpec)).toBe(rs);
    expect(specOf(specs, PercentageSpec)).toBeNull();
    expect(specOf(null, RegionSpec)).toBeNull();
  });

  it("SpecName and Validate", () => {
    expect(new AttributeSpec({ key: "beta", value: true }).specName()).toBe("AttributeSpec");
    expect(() => new AttributeSpec({ key: "", value: true }).validate()).toThrow("AttributeSpec: Key must not be empty");
    expect(() => new AttributeSpec({ key: "beta", value: true }).validate()).not.toThrow();
    expect(new PercentageSpec({ percentage: 0.5 }).specName()).toBe("PercentageSpec");
    expect(() => new PercentageSpec({ percentage: -0.1 }).validate())
      .toThrow("PercentageSpec: Percentage must be between 0 and 1, got -0.100000");
    expect(() => new PercentageSpec({ percentage: 1.1 }).validate()).toThrow();
    expect(() => new PercentageSpec({ percentage: 0.5 }).validate()).not.toThrow();
    expect(new RegionSpec({ region: "KR" }).specName()).toBe("RegionSpec");
    expect(() => new RegionSpec({ region: "" }).validate()).toThrow("RegionSpec: Region must not be empty");
    expect(() => new RegionSpec({ region: "KR" }).validate()).not.toThrow();
  });

  it("buildFeatureContext", () => {
    const uc = { user: "someUser", id: "u-1", region: "KR", attributes: { beta: true } };
    const ctx = buildFeatureContext("myFeature", uc);
    expect(ctx.get("featureName")).toBe("myFeature");
    expect(ctx.get("user")).toBe(uc.user);
    expect(ctx.get("id")).toBe(uc.id);
    expect(ctx.get("region")).toBe(uc.region);
    expect(ctx.get("attributes")).toBe(uc.attributes);
  });

  it("Flags.evaluateTrace branches", () => {
    let flags = newFlags();
    expect(thrown(() => flags.evaluateTrace("missing", {}))).toBeInstanceOf(Error);

    flags = newFlags();
    flags.register("cycle", cycleGraph("feature:cycle"));
    expect(thrown(() => flags.evaluateTrace("cycle", {}))).toBeInstanceOf(Error);

    flags = newFlags();
    flags.register("empty", new Graph("feature:empty"));
    const r = flags.evaluateTrace("empty", {});
    expect(r.enabled).toBe(false);
    expect(r.verdict).toBe(-1);

    flags = newFlags();
    flags.register("dark-mode-off", betaGraph("feature:dark-mode-off"));
    expect(flags.evaluateTrace("dark-mode-off", { attributes: { beta: false } }).enabled).toBe(false);
  });

  it("Flags.evaluateTrace", () => {
    const flags = newFlags();
    flags.register("dark-mode", betaGraph("feature:dark-mode"));
    const r = flags.evaluateTrace("dark-mode", { attributes: { beta: true } });
    expect(r.enabled).toBe(true);
    expect(r.trace.length).toBeGreaterThan(0);
  });

  it("Flags.isEnabled", () => {
    let flags = newFlags();
    flags.register("cycle", cycleGraph("feature:cycle"));
    expect(thrown(() => flags.isEnabled("cycle", {}))).toBeInstanceOf(Error);

    flags = newFlags();
    flags.register("empty", new Graph("feature:empty"));
    expect(flags.isEnabled("empty", {})).toBe(false);

    flags = newFlags();
    flags.register("dark-mode", betaGraph("feature:dark-mode"));
    expect(flags.isEnabled("dark-mode", { attributes: { beta: false } })).toBe(false);
    expect(flags.isEnabled("dark-mode", { attributes: { beta: true } })).toBe(true);

    expect(() => newFlags().isEnabled("nonexistent", {})).toThrow("feature not registered: nonexistent");
  });

  it("Flags.isEnabled legacy defeat", () => {
    const flags = newFlags();
    const g = new Graph("feature:dark-mode");
    const beta = g.rule(IsBetaUser).with(at("beta", "attributes", "beta"));
    const legacy = g.counter(IsLegacyBrowser).with(at("legacy-browser", "attributes", "legacy_browser"));
    const internal = g.except(IsInternalStaff).with(at("internal", "attributes", "internal"));
    legacy.attacks(beta);
    internal.attacks(legacy);
    flags.register("dark-mode", g);
    // beta + legacy + internal → internal defeats legacy → enabled
    expect(flags.isEnabled("dark-mode", { attributes: { beta: true, legacy_browser: true, internal: true } })).toBe(true);
  });

  function twoFlags(): Flags {
    const flags = newFlags();
    flags.register("a", betaGraph("feature:a"));
    const g2 = new Graph("feature:b");
    g2.rule(IsRegion).with(at("user-region", "region")).with(new RegionSpec({ region: "KR" }));
    flags.register("b", g2);
    return flags;
  }

  it("Flags.list", () => {
    expect(twoFlags().list({ region: "KR", attributes: { beta: true } })).toEqual(["a", "b"]);
    expect(twoFlags().list({ region: "US", attributes: { beta: false } })).toEqual([]);
    expect(newFlags().list({})).toEqual([]);
    const flags = newFlags();
    flags.register("cycle", cycleGraph("feature:cycle"));
    expect(thrown(() => flags.list({}))).toBeInstanceOf(Error);
  });

  it("Flags percentage deterministic", () => {
    const flags = newFlags();
    const g = new Graph("feature:rollout");
    g.rule(IsUserInPercentage).with(at("user-id", "id")).with(new PercentageSpec({ percentage: 0.5 }));
    flags.register("rollout", g);
    const uc = { id: "user-42" };
    expect(flags.isEnabled("rollout", uc)).toBe(flags.isEnabled("rollout", uc));
  });

  it("Flags.register", () => {
    let flags = newFlags();
    const g = new Graph("feature:a");
    flags.register("a", g);
    expect(internals(flags).order).toEqual(["a"]);
    expect(internals(flags).features.get("a")).toBe(g);

    flags = newFlags();
    flags.register("a", new Graph("feature:a-v1"));
    const g2 = new Graph("feature:a-v2");
    flags.register("a", g2);
    expect(internals(flags).order).toEqual(["a"]);
    expect(internals(flags).features.get("a")).toBe(g2);
  });

  it("HasAttribute branches", () => {
    const attrs = at("attributes", "attributes");
    let ctx = newContext();
    ctx.set("attributes", { plan: "pro" });
    expect(HasAttribute(ctx, [attrs])[1]).toBeInstanceOf(Error);
    ctx = newContext();
    ctx.set("attributes", "not-a-map");
    expect(HasAttribute(ctx, [attrs, new AttributeSpec({ key: "plan", value: "pro" })])[1]).toBeInstanceOf(Error);
  });

  it("HasAttribute", () => {
    const cases: [Record<string, unknown>, string, unknown, number][] = [
      [{ plan: "pro" }, "plan", "pro", 1],
      [{ plan: "free" }, "plan", "pro", -1],
      [{}, "plan", "pro", -1],
    ];
    for (const [attr, key, value, want] of cases) {
      const ctx = newContext();
      ctx.set("attributes", attr);
      expect(HasAttribute(ctx, [at("attributes", "attributes"), new AttributeSpec({ key, value })])[0]).toBe(want);
    }
  });

  it("hashPercentage", () => {
    expect(hashPercentage("user-abc")).toBe(hashPercentage("user-abc"));
    // Known FNV-1a 32 values: "" → 0x811c9dc5, "a" → 0xe40c292c.
    expect(hashPercentage("")).toBe(0x811c9dc5 / 2 ** 32);
    expect(hashPercentage("a")).toBe(0xe40c292c / 2 ** 32);
    // Values printed by Go's hashPercentage (fnv.New32a), including multi-byte UTF-8.
    expect(hashPercentage("user-123")).toBe(0.5491302355658263);
    expect(hashPercentage("한글")).toBe(0.9000065627042204);
    expect(hashPercentage("user-42")).toBe(0.009284238098189235);
    const counts = new Array<number>(10).fill(0);
    for (let i = 0; i < 10000; i++) {
      const h = hashPercentage(`user-${i}`);
      expect(h >= 0 && h < 1).toBe(true);
      counts[Math.min(Math.floor(h * 10), 9)]++;
    }
    for (const c of counts) expect(Math.abs(c - 1000) / 1000).toBeLessThanOrEqual(0.25);
  });
});
