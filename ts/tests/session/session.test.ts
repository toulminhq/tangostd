import { describe, it, expect } from "vitest";
import { fileURLToPath } from "node:url";
import { newContext, registryCheck, InSpec, OutSpec, type Specs } from "toulmin";
import { Delete, Funcs, Get, Set, init, newMemorySession, type SessionModel } from "../../src/session/index.js";
import { requireModel } from "../../src/session/model.js";
import { ServiceError } from "../../src/errors/index.js";

const dir = fileURLToPath(new URL("../../src/session", import.meta.url));

/** errModel fails on get (Go: errModel embedding a nil SessionModel). */
const errModel: SessionModel = {
  set: () => Promise.reject(new Error("not implemented")),
  get: () => Promise.reject(new Error("session down")),
  delete: () => Promise.reject(new Error("not implemented")),
};

function rawStore(m: SessionModel): Map<string, { value: string; expiresAt: number }> {
  return (m as unknown as { store: Map<string, { value: string; expiresAt: number }> }).store;
}

const sleep = (ms: number) => new Promise((r) => setTimeout(r, ms));

describe("session", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("Init / requireModel", () => {
    init(null);
    expect(() => requireModel()).toThrow("session: model not configured (call session.Init first)");
    const m = newMemorySession();
    init(m);
    expect(requireModel()).toBe(m);
  });

  it("Delete", async () => {
    const m = newMemorySession();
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
    const m = newMemorySession();
    init(m);
    await m.set("live", "v", 60_000);
    await m.set("blank", "", 60_000);
    await m.set("old", "v", -1000);
    await m.set("obj", { a: 1 }, 60_000);
    const out = new OutSpec({ name: "value", path: ["stored"] });
    const cases: [string, unknown, boolean, boolean][] = [
      ["live", "v", true, false],
      ["blank", "", true, false],
      ["old", undefined, false, true],
      ["none", undefined, false, true],
    ];
    for (const [key, want, written, notFound] of cases) {
      const ctx = newContext();
      let err: unknown = null;
      try {
        await Get(ctx, [new InSpec({ name: "key", value: key }), out]);
      } catch (e) {
        err = e;
      }
      const isNotFound = err instanceof ServiceError && err.status === 404 && err.code === "not_found";
      expect(isNotFound, key).toBe(notFound);
      expect(err !== null && !isNotFound, key).toBe(false);
      expect(ctx.get("stored"), key).toBe(want);
      expect(ctx.get("stored") !== undefined, key).toBe(written);
    }
    const ctx = newContext();
    const key = new InSpec({ name: "key", value: "live" });
    await expect(Get(ctx, [out])).rejects.toThrow();
    await expect(Get(ctx, [new InSpec({ name: "key", value: "obj" }), out])).rejects.toThrow();
    init(errModel);
    await expect(Get(ctx, [key, out])).rejects.toThrow("session down");
    init(null);
    await expect(Get(ctx, [key, out])).rejects.toThrow();
  });

  it("Set", async () => {
    const m = newMemorySession();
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

  it("MemorySession delete", async () => {
    const m = newMemorySession();
    await m.set("k", "v", 60_000);
    await m.delete("k");
    expect((await m.get("k")).found).toBe(false);
    await expect(m.delete("none")).resolves.toBeUndefined();
  });

  it("MemorySession get", async () => {
    // Go also checks that decoding "v" into an int fails; TS get returns the
    // decoded value without a destination type, so that case has no counterpart.
    const m = newMemorySession();
    await m.set("live", "v", 60_000);
    await m.set("blank", "", 60_000);
    await m.set("old", "v", -1000);
    expect(await m.get("live")).toEqual({ found: true, value: "v" });
    expect(await m.get("blank")).toEqual({ found: true, value: "" });
    expect(await m.get("old")).toEqual({ found: false });
    expect(await m.get("none")).toEqual({ found: false });
  });

  it("MemorySession set", async () => {
    const m = newMemorySession();
    await m.set("k", { a: 1 }, 60_000);
    expect(rawStore(m).get("k")?.value).toBe(`{"a":1}`);
    expect(await m.get("k")).toEqual({ found: true, value: { a: 1 } });
    await expect(m.set("bad", () => 1, 60_000)).rejects.toThrow();
    await m.set("sorted", { b: 1, a: { d: 2, c: 3 } }, 60_000);
    expect(rawStore(m).get("sorted")?.value).toBe(`{"a":{"c":3,"d":2},"b":1}`);
  });

  it("newMemorySession", async () => {
    expect(await newMemorySession().get("none")).toEqual({ found: false });
  });

  it("MemorySession expiry", async () => {
    const c = newMemorySession();
    await c.set("k2", "data", 1);
    await sleep(5);
    expect((await c.get("k2")).found).toBe(false);
  });

  it("MemorySession set/get/delete", async () => {
    const c = newMemorySession();
    await c.set("k1", "hello", 10_000);
    expect(await c.get("k1")).toEqual({ found: true, value: "hello" });
    await c.delete("k1");
    expect((await c.get("k1")).found).toBe(false);
  });

  it("MemorySession set overwrite", async () => {
    const c = newMemorySession();
    await c.set("k3", "v1", 10_000);
    await c.set("k3", "v2", 10_000);
    expect((await c.get("k3")).value).toBe("v2");
  });

  it("MemorySession struct value", async () => {
    const s = newMemorySession();
    const data = { user: "alice", role: "admin" };
    await s.set("k4", data, 10_000);
    expect(await s.get("k4")).toEqual({ found: true, value: data });
  });
});
