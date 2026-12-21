import { describe, it, expect, beforeEach, afterEach, vi } from "vitest";
import { fileURLToPath } from "node:url";
import { InSpec, newContext, registryCheck, type RuleFunc } from "tangine";
import { Check, Funcs, init, ownerships, type OwnershipMapping } from "../../src/authz/index.js";
import { state } from "../../src/authz/state.js";

const ctx = newContext();
const input = (name: string, value: unknown) => new InSpec({ name, value });
const valid = [input("action", "view"), input("resource", "post")];

describe("authz", () => {
  beforeEach(() => { vi.stubEnv("DISABLE_AUTHZ", ""); });
  afterEach(() => {
    state.policy = null;
    state.ownerships = null;
    vi.unstubAllEnvs();
  });

  it("registers Check", () => {
    expect(() => registryCheck(Funcs, fileURLToPath(new URL("../../src/authz", import.meta.url)))).not.toThrow();
  });

  it("does not retain an earlier allow after failed initialization", () => {
    expect(Check(ctx, valid)[0]).toBe(-1);
    init(() => [1, null], null);
    expect(Check(ctx, valid)).toEqual([1, null]);
    expect(() => init(null, null)).toThrow("policy rule is required");
    expect(Check(ctx, valid)[0]).toBe(-1);
  });

  it("retains ownership metadata while disabled and clears the previous policy", () => {
    const mappings: OwnershipMapping[] = [{ resource: "gig", table: "gigs", column: "client_id" }];
    init(() => [1, null], null);
    vi.stubEnv("DISABLE_AUTHZ", "1");
    init(null, mappings);
    expect(ownerships()).toBe(mappings);
    expect(Check(ctx, [])).toEqual([1, null]);
    vi.stubEnv("DISABLE_AUTHZ", "");
    expect(Check(ctx, valid)[0]).toBe(-1);
  });

  it("validates inputs before invoking the host and preserves both argument identities", () => {
    const policy = vi.fn<RuleFunc>(() => [1, { source: "host" }]);
    init(policy, null);
    for (const specs of [
      [], [valid[0]], [input("action", 1), valid[1]], [...valid, input("resource-id", false)],
      [...valid, input("owners", [])], [...valid, input("owners", { post: 1 })],
    ]) expect(Check(ctx, specs)[0]).toBe(-1);
    expect(policy).not.toHaveBeenCalled();
    expect(Check(ctx, valid)).toEqual([1, null]);
    expect(policy.mock.calls[0][0]).toBe(ctx);
    expect(policy.mock.calls[0][1]).toBe(valid);
  });

  it("allows only a numeric +1 with no error", () => {
    const error = new Error("host failure");
    for (const verdict of [true, false, 0, -1, 0.5, 2, NaN]) {
      init(() => [verdict, null], null);
      expect(Check(ctx, valid)).toEqual([-1, expect.any(Error)]);
    }
    init(() => [1, error], null);
    expect(Check(ctx, valid)).toEqual([-1, error]);
    init(() => { throw error; }, null);
    expect(Check(ctx, valid)).toEqual([-1, error]);
  });
});
