import { describe, it, expect } from "vitest";
import { fileURLToPath } from "node:url";
import { newContext, registryCheck, InSpec, OutSpec, type Specs } from "tangine";
import { Delete, Funcs, Get, Set, init, newMemoryCache, type CacheModel } from "../../src/cache/index.js";
import { requireModel } from "../../src/cache/model.js";

const dir = fileURLToPath(new URL("../../src/cache", import.meta.url));

/** errModel fails on get (Go: errModel embedding a nil CacheModel). */
const errModel: CacheModel = {
  set: () => Promise.reject(new Error("not implemented")),
  get: () => Promise.reject(new Error("cache down")),
  delete: () => Promise.reject(new Error("not implemented")),
};

function rawStore(m: CacheModel): Map<string, { value: string; expiresAt: number }> {
  return (m as unknown as { store: Map<string, { value: string; expiresAt: number }> }).store;
}

const sleep = (ms: number) => new Promise((r) => setTimeout(r, ms));

describe("cache", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("Init / requireModel", () => {
    init(null);
    expect(() => requireModel()).toThrow("cache: model not configured (call cache.Init first)");
    const m = newMemoryCache();
    init(m);
    expect(requireModel()).toBe(m);
  });

  it("Delete", async () => {
    const m = newMemoryCache();
    init(m);
    await m.set("k", "v", 60_000);
    const ctx = newContext();
    await Delete(ctx, [new InSpec({ name: "key", value: "k" })]);
    expect((await m.get("k")).found).toBe(false);
    await expect(Delete(ctx, [])).rejects.toThrow();
    init(null);
    await expect(Delete(ctx, [new InSpec({ name: "key", value: "k" })])).rejects.toThrow();
  });

  it("Get", async () => {
    const m = newMemoryCache();
    init(m);
    await m.set("live", "v", 60_000);
    await m.set("blank", "", 60_000);
    await m.set("old", "v", -1000);
    await m.set("obj", { a: 1 }, 60_000);
    const out = new OutSpec({ name: "value", path: ["cached"] });
    const cases: [string, unknown, boolean][] = [
      ["live", "v", true],
      ["blank", "", true],
      ["old", undefined, false],
      ["none", undefined, false],
    ];
    for (const [key, want, written] of cases) {
      const ctx = newContext();
      await Get(ctx, [new InSpec({ name: "key", value: key }), out]);
      expect(ctx.get("cached"), key).toBe(want);
      expect(ctx.get("cached") !== undefined, key).toBe(written);
    }
    const ctx = newContext();
    const key = new InSpec({ name: "key", value: "live" });
    await expect(Get(ctx, [out])).rejects.toThrow();
    await expect(Get(ctx, [new InSpec({ name: "key", value: "obj" }), out])).rejects.toThrow();
    init(errModel);
    await expect(Get(ctx, [key, out])).rejects.toThrow("cache down");
    init(null);
    await expect(Get(ctx, [key, out])).rejects.toThrow();
  });

  it("Set", async () => {
    const m = newMemoryCache();
    init(m);
    const ctx = newContext();
    const key = new InSpec({ name: "key", value: "k" });
    const value = new InSpec({ name: "value", value: "v" });
    const ttl = new InSpec({ name: "ttl", value: 60 });
    await Set(ctx, [key, value, ttl]);
    expect(await m.get("k")).toEqual({ found: true, value: "v" });
    const bad: Specs[] = [[value, ttl], [key, ttl], [key, value]];
    for (const s of bad) await expect(Set(ctx, s)).rejects.toThrow();
    init(null);
    await expect(Set(ctx, [key, value, ttl])).rejects.toThrow();
  });

  it("MemoryCache delete", async () => {
    const m = newMemoryCache();
    await m.set("k", "v", 60_000);
    await m.delete("k");
    expect((await m.get("k")).found).toBe(false);
    await expect(m.delete("none")).resolves.toBeUndefined();
  });

  it("MemoryCache get", async () => {
    // Go also checks that decoding "v" into an int fails; TS get returns the
    // decoded value without a destination type, so that case has no counterpart.
    const m = newMemoryCache();
    await m.set("live", "v", 60_000);
    await m.set("blank", "", 60_000);
    await m.set("old", "v", -1000);
    expect(await m.get("live")).toEqual({ found: true, value: "v" });
    expect(await m.get("blank")).toEqual({ found: true, value: "" });
    expect(await m.get("old")).toEqual({ found: false });
    expect(await m.get("none")).toEqual({ found: false });
  });

  it("MemoryCache set", async () => {
    const m = newMemoryCache();
    await m.set("k", { a: 1 }, 60_000);
    expect(rawStore(m).get("k")?.value).toBe(`{"a":1}`);
    expect(await m.get("k")).toEqual({ found: true, value: { a: 1 } });
    await expect(m.set("bad", () => 1, 60_000)).rejects.toThrow();
    await m.set("sorted", { b: 1, a: { d: 2, c: 3 } }, 60_000);
    expect(rawStore(m).get("sorted")?.value).toBe(`{"a":{"c":3,"d":2},"b":1}`);
  });

  it("newMemoryCache", async () => {
    expect(await newMemoryCache().get("none")).toEqual({ found: false });
  });

  it("MemoryCache expiry", async () => {
    const c = newMemoryCache();
    await c.set("k2", "data", 1);
    await sleep(5);
    expect((await c.get("k2")).found).toBe(false);
  });

  it("MemoryCache set/get/delete", async () => {
    const c = newMemoryCache();
    await c.set("k1", "hello", 10_000);
    expect(await c.get("k1")).toEqual({ found: true, value: "hello" });
    await c.delete("k1");
    expect((await c.get("k1")).found).toBe(false);
  });

  it("MemoryCache set overwrite", async () => {
    const c = newMemoryCache();
    await c.set("k3", "v1", 10_000);
    await c.set("k3", "v2", 10_000);
    expect((await c.get("k3")).value).toBe("v2");
  });
});
