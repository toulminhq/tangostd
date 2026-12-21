import { describe, it, expect } from "vitest";
import { fileURLToPath } from "node:url";
import { newContext, registryCheck, InSpec, type Specs } from "tangine";
import { Funcs, IsCurrentState, IsExpired, IsOwner, ExpirySpec, OwnerSpec } from "../../src/state/index.js";
import { scalarArg } from "../../src/state/scalar-arg.js";
import { scalarForm } from "../../src/state/scalar-form.js";

const dir = fileURLToPath(new URL("../../src/state", import.meta.url));
const hour = 3600_000;

type Case = [string, Specs, number, boolean];

function check(fn: typeof IsOwner, ctx: ReturnType<typeof newContext>, cases: Case[]): void {
  for (const [name, specs, want, wantErr] of cases) {
    const [got, ev] = fn(ctx, specs);
    const isErr = ev instanceof Error;
    expect({ name, got, isErr, nilEv: wantErr || ev === null }).toEqual({ name, got: want, isErr: wantErr, nilEv: true });
  }
}

describe("state rules", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("IsCurrentState", () => {
    const ctx = newContext();
    ctx.set("from", "pending");
    ctx.set("currentState", "pending");
    const from = new InSpec({ name: "from", path: ["from"] });
    const current = new InSpec({ name: "current-state", path: ["currentState"] });
    check(IsCurrentState, ctx, [
      ["match", [from, current], 1, false],
      ["mismatch", [new InSpec({ name: "from", value: "draft" }), current], -1, false],
      ["from missing", [current], -1, true],
      ["current-state missing", [from], -1, true],
    ]);
    // both ctx keys absent
    check(IsCurrentState, newContext(), [["missing keys", [from, current], -1, true]]);
    for (const [f, c, want] of [["pending", "pending", 1], ["pending", "accepted", -1]] as const) {
      const ctx2 = newContext();
      ctx2.set("from", f);
      ctx2.set("currentState", c);
      expect(IsCurrentState(ctx2, [from, current])[0]).toBe(want);
    }
  });

  it("IsCurrentState value types", () => {
    const pair = (a: unknown, b: unknown): Specs => [new InSpec({ name: "from", value: a }), new InSpec({ name: "current-state", value: b })];
    check(IsCurrentState, newContext(), [
      ["number = string", pair(2, "2"), 1, false],
      ["bigint = string", pair(2n, "2"), 1, false],
      ["string = string", pair("pending", "pending"), 1, false],
      ["number != other number", pair(2, 3), -1, false],
      ["empty both", pair("", ""), -1, false],
      ["nil both", pair(null, null), -1, false],
      ["bool from", pair(false, "false"), -1, true],
      ["bool current-state", pair("true", true), -1, true],
    ]);
  });

  it("IsExpired", () => {
    const past = new Date(Date.now() - hour);
    const future = new Date(Date.now() + hour);
    const ctx = newContext();
    ctx.set("resource", { ExpiresAt: past });
    check(IsExpired, ctx, [
      ["ExpirySpec past", [new InSpec({ name: "from", value: "x" }), new ExpirySpec(past)], 1, false],
      ["ExpirySpec future", [new ExpirySpec(future)], -1, false],
      ["ExpirySpec wins over input", [new InSpec({ name: "expires-at", value: past }), new ExpirySpec(future)], -1, false],
      ["in expires-at from ctx path", [new InSpec({ name: "expires-at", path: ["resource", "ExpiresAt"] })], 1, false],
      ["in expires-at future", [new InSpec({ name: "expires-at", value: future })], -1, false],
      ["expires-at missing", [], -1, true],
      ["expires-at wrong type", [new InSpec({ name: "expires-at", value: "tomorrow" })], -1, true],
    ]);
  });

  it("IsOwner", () => {
    const ctx = newContext();
    ctx.set("userID", "u1");
    ctx.set("resourceOwnerID", "u1");
    const userID = new InSpec({ name: "user-id", path: ["userID"] });
    const owner = new InSpec({ name: "resource-owner-id", path: ["resourceOwnerID"] });
    check(IsOwner, ctx, [
      ["owner", [new OwnerSpec(), userID, owner], 1, false],
      ["not owner", [userID, new InSpec({ name: "resource-owner-id", value: "u2" })], -1, false],
      ["user-id missing", [owner], -1, true],
      ["resource-owner-id missing", [userID], -1, true],
    ]);
    check(IsOwner, newContext(), [["missing keys", [userID, owner], -1, true]]);
    for (const [u, o, want] of [["u1", "u1", 1], ["u1", "u2", -1]] as const) {
      const ctx2 = newContext();
      ctx2.set("userID", u);
      ctx2.set("resourceOwnerID", o);
      expect(IsOwner(ctx2, [new OwnerSpec(), userID, owner])[0]).toBe(want);
    }
  });

  it("IsOwner ID types", () => {
    const pair = (a: unknown, b: unknown): Specs => [new InSpec({ name: "user-id", value: a }), new InSpec({ name: "resource-owner-id", value: b })];
    check(IsOwner, newContext(), [
      ["number = number", pair(5, 5), 1, false],
      ["number = string", pair(5, "5"), 1, false],
      ["string = number", pair("5", 5), 1, false],
      ["bigint = string", pair(9007199254740993n, "9007199254740993"), 1, false],
      ["big bigint != neighbour string", pair(9007199254740993n, "9007199254740992"), -1, false],
      ["number != other number", pair(5, 6), -1, false],
      ["number != other string", pair(5, "6"), -1, false],
      ["leading zero is not 5", pair(5, "05"), -1, false],
      ["decimal text is not 5", pair(5, "5.0"), -1, false],
      ["exponent text is not 5", pair(5, "5e0"), -1, false],
      ["nil both", pair(null, null), -1, false],
      ["empty both", pair("", ""), -1, false],
      ["nil vs 0", pair(null, 0), -1, false],
      ["bool id", pair(true, "true"), -1, true],
      ["bool owner", pair("true", true), -1, true],
    ]);
  });

  it("specs", () => {
    expect(new ExpirySpec().specName()).toBe("ExpirySpec");
    expect(() => new ExpirySpec().validate()).not.toThrow();
    expect(new OwnerSpec().specName()).toBe("OwnerSpec");
    expect(() => new OwnerSpec().validate()).not.toThrow();
  });

  it("scalarArg", () => {
    const inp = (v: unknown): Specs => [new InSpec({ name: "id", value: v })];
    expect(() => scalarArg(newContext(), [], "id")).toThrow('state: missing input "id"');
    expect(scalarArg(newContext(), inp(null), "id")).toBe("");
    expect(() => scalarArg(newContext(), inp(["a"]), "id")).toThrow("want string or number");
    expect(scalarArg(newContext(), inp("u1"), "id")).toBe("u1");
    expect(scalarArg(newContext(), inp(5), "id")).toBe("5");
  });

  it("scalarForm", () => {
    const cases: [unknown, string, boolean][] = [
      ["u1", "u1", true],
      ["", "", true],
      [5, "5", true],
      [-5, "-5", true],
      [9007199254740993n, "9007199254740993", true],
      [18446744073709551615n, "18446744073709551615", true],
      [0.1, "0.1", true],
      [1234567, "1234567", true],
      [5.5, "5.5", true],
      [1e21, "1000000000000000000000", true],
      [1e-7, "0.0000001", true],
      [1.5e-7, "0.00000015", true],
      [1.25e22, "12500000000000000000000", true],
      [null, "", false],
      [undefined, "", false],
      [true, "", false],
      [["5"], "", false],
      [{}, "", false],
    ];
    for (const [v, want, ok] of cases) expect(scalarForm(v)).toEqual([want, ok]);
  });
});
