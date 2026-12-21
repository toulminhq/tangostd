import { describe, it, expect } from "vitest";
import { fileURLToPath } from "node:url";
import { InSpec, newContext, registryCheck, type Specs } from "tangine";
import {
  Funcs, HasHeader, HeaderSpec, IPListSpec, IsAuthenticated, IsIPInList, IsInRole, IsOwner, IsRateLimited,
  OwnerSpec, RoleSpec,
} from "../../src/policy/index.js";
import { isNilValue, sameIP, scalarArg, scalarForm } from "../../src/policy/helpers.js";

const dir = fileURLToPath(new URL("../../src/policy", import.meta.url));

class TestUser {
  id: string; role: string; email: string;
  constructor(s: { id?: string; role?: string; email?: string } = {}) {
    this.id = s.id ?? ""; this.role = s.role ?? ""; this.email = s.email ?? "";
  }
}

class NilUserClaims {
  id: string;
  constructor(id: string) { this.id = id; }
}

class MockLimiter {
  constructor(private limited: Record<string, boolean>) {}
  isLimited(key: string): boolean { return this.limited[key] === true; }
}

const inp = (name: string, value: unknown) => new InSpec({ name, value });
const at = (name: string, ...path: string[]) => new InSpec({ name, path });

type Case = { name: string; specs: Specs; want: number; wantErr: boolean };

function checkTable(rule: (ctx: ReturnType<typeof newContext>, specs: Specs) => [number, unknown], ctx: ReturnType<typeof newContext>, cases: Case[]) {
  for (const c of cases) {
    const [got, ev] = rule(ctx, c.specs);
    const isErr = ev instanceof Error;
    expect({ name: c.name, got, isErr, nilEv: c.wantErr || ev === null })
      .toEqual({ name: c.name, got: c.want, isErr: c.wantErr, nilEv: true });
  }
}

describe("policy", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("HasHeader rule", () => {
    const ctx = newContext();
    ctx.set("headers", { "X-Token": "secret", "X-Empty": "" });
    ctx.set("bad", "not-a-map");
    const headers = at("headers", "headers");
    checkTable(HasHeader, ctx, [
      { name: "HeaderSpec present", specs: [headers, new HeaderSpec({ header: "X-Token" })], want: 1, wantErr: false },
      { name: "HeaderSpec empty value", specs: [new HeaderSpec({ header: "X-Empty" }), headers], want: -1, wantErr: false },
      { name: "HeaderSpec absent", specs: [headers, new HeaderSpec({ header: "X-Other" })], want: -1, wantErr: false },
      { name: "in header present", specs: [headers, inp("header", "X-Token")], want: 1, wantErr: false },
      { name: "in header absent", specs: [headers, inp("header", "X-Other")], want: -1, wantErr: false },
      { name: "headers missing", specs: [new HeaderSpec({ header: "X-Token" })], want: -1, wantErr: false },
      { name: "header missing", specs: [headers], want: -1, wantErr: true },
      { name: "headers wrong type", specs: [new HeaderSpec({ header: "X-Token" }), at("headers", "bad")], want: -1, wantErr: true },
    ]);
  });

  it("HasHeader branches", () => {
    const headers = at("headers", "headers");
    let ctx = newContext();
    ctx.set("headers", { "X-Internal-Token": "secret" });
    let [got, ev] = HasHeader(ctx, [headers]);
    expect(got).toBe(-1);
    expect(ev).toBeInstanceOf(Error);

    ctx = newContext();
    ctx.set("headers", "not-a-map");
    [got] = HasHeader(ctx, [headers, new HeaderSpec({ header: "X-Internal-Token" })]);
    expect(got).toBe(-1);

    ctx = newContext();
    [got] = HasHeader(ctx, [headers, new HeaderSpec({ header: "X-Internal-Token" })]);
    expect(got).toBe(-1);
  });

  it("HasHeader", () => {
    const cases: [Record<string, string>, string, number][] = [
      [{ "X-Internal-Token": "secret" }, "X-Internal-Token", 1],
      [{}, "X-Internal-Token", -1],
      [{ "X-Internal-Token": "" }, "X-Internal-Token", -1],
    ];
    for (const [h, name, want] of cases) {
      const ctx = newContext();
      ctx.set("headers", h);
      expect(HasHeader(ctx, [at("headers", "headers"), new HeaderSpec({ header: name })])[0]).toBe(want);
    }
  });

  it("IsAuthenticated rule", () => {
    const ctx = newContext();
    ctx.set("user", new TestUser({ id: "u1" }));
    ctx.set("nobody", null);
    for (const [specs, want] of [
      [[at("user", "user")], 1],
      [[inp("user", "alice")], 1],
      [[at("user", "nobody")], -1],
      [[], -1],
    ] as [Specs, number][]) {
      expect(IsAuthenticated(ctx, specs)).toEqual([want, null]);
    }
  });

  it("IsAuthenticated", () => {
    for (const [user, want] of [[new TestUser({ id: "u1" }), 1], [null, -1]] as [unknown, number][]) {
      const ctx = newContext();
      ctx.set("user", user);
      expect(IsAuthenticated(ctx, [at("user", "user")])[0]).toBe(want);
    }
    // user key unset
    expect(IsAuthenticated(newContext(), [at("user", "user")])).toEqual([-1, null]);
  });

  it("IsInRole rule", () => {
    const ctx = newContext();
    ctx.set("user", new TestUser({ id: "u1", role: "admin" }));
    ctx.set("role", "admin");
    const user = at("user", "user");
    const userRole = at("user-role", "role");
    checkTable(IsInRole, ctx, [
      { name: "RoleSpec match", specs: [user, userRole, new RoleSpec({ role: "admin" })], want: 1, wantErr: false },
      { name: "RoleSpec mismatch", specs: [new RoleSpec({ role: "editor" }), user, userRole], want: -1, wantErr: false },
      { name: "RoleSpec wins over in role", specs: [user, userRole, inp("role", "editor"), new RoleSpec({ role: "admin" })], want: 1, wantErr: false },
      { name: "in role match", specs: [user, userRole, inp("role", "admin")], want: 1, wantErr: false },
      { name: "in role mismatch", specs: [user, userRole, inp("role", "editor")], want: -1, wantErr: false },
      { name: "no user", specs: [userRole, new RoleSpec({ role: "admin" })], want: -1, wantErr: false },
      { name: "user-role missing", specs: [user, new RoleSpec({ role: "admin" })], want: -1, wantErr: true },
      { name: "role missing", specs: [user, userRole], want: -1, wantErr: true },
      { name: "role wrong type", specs: [user, userRole, inp("role", true)], want: -1, wantErr: true },
      { name: "role number vs name", specs: [user, userRole, inp("role", 1)], want: -1, wantErr: false },
    ]);
  });

  it("IsInRole empty specs", () => {
    const ctx = newContext();
    ctx.set("user", new TestUser({ role: "admin" }));
    ctx.set("role", "admin");
    const [got, ev] = IsInRole(ctx, [at("user", "user"), at("user-role", "role")]);
    expect(got).toBe(-1);
    expect(ev).toBeInstanceOf(Error);
  });

  it("IsInRole", () => {
    const cases: [unknown, string, string, number][] = [
      [new TestUser({ role: "admin" }), "admin", "admin", 1],
      [new TestUser({ role: "user" }), "admin", "user", -1],
      [null, "admin", "", -1],
    ];
    for (const [user, role, ctxRole, want] of cases) {
      const ctx = newContext();
      ctx.set("user", user);
      ctx.set("role", ctxRole);
      expect(IsInRole(ctx, [at("user", "user"), at("user-role", "role"), new RoleSpec({ role })])[0]).toBe(want);
    }
  });

  // Go json.Number is a string here; Go int and int64 are both number.
  it("IsInRole value types", () => {
    const ctx = newContext();
    const user = inp("user", new TestUser({ id: "u1" }));
    const cases: [string, unknown, unknown, RoleSpec | null, number][] = [
      ["int64 = string", 2, "2", null, 1],
      ["int = json.Number", 2, "2", null, 1],
      ["int64 = RoleSpec", 2, null, new RoleSpec({ role: "2" }), 1],
      ["string = string", "admin", "admin", null, 1],
      ["int64 != other string", 2, "3", null, -1],
      ["name != number", "admin", 1, null, -1],
      ["empty both", "", "", null, -1],
      ["empty RoleSpec", "", null, new RoleSpec(), -1],
      ["nil user-role", null, "admin", null, -1],
    ];
    for (const [name, have, want, spec, result] of cases) {
      const specs: Specs = [user, inp("user-role", have), spec ?? inp("role", want)];
      expect({ name, r: IsInRole(ctx, specs) }).toEqual({ name, r: [result, null] });
    }
  });

  it("IsIPInList rule", () => {
    const ctx = newContext();
    ctx.set("clientIP", "1.2.3.4");
    ctx.set("badIP", 12345);
    const ip = at("client-ip", "clientIP");
    const block = new IPListSpec({ purpose: "blocklist", list: ["9.9.9.9", "1.2.3.4"] });
    const other = new IPListSpec({ purpose: "whitelist", list: ["10.0.0.1"] });
    checkTable(IsIPInList, ctx, [
      { name: "IPListSpec in list", specs: [ip, block], want: 1, wantErr: false },
      { name: "IPListSpec not in list", specs: [other, ip], want: -1, wantErr: false },
      { name: "in list in list", specs: [ip, inp("list", ["1.2.3.4"])], want: 1, wantErr: false },
      { name: "in list empty", specs: [ip, inp("list", [])], want: -1, wantErr: false },
      { name: "list missing", specs: [ip], want: -1, wantErr: true },
      { name: "client-ip missing", specs: [block], want: -1, wantErr: true },
      { name: "client-ip wrong type", specs: [block, at("client-ip", "badIP")], want: -1, wantErr: true },
    ]);
  });

  it("IsIPInList branches", () => {
    const ip = at("client-ip", "clientIP");
    const list = new IPListSpec({ purpose: "blocklist", list: ["1.2.3.4"] });
    let ctx = newContext();
    ctx.set("clientIP", "1.2.3.4");
    const [got, ev] = IsIPInList(ctx, [ip]);
    expect(got).toBe(-1);
    expect(ev).toBeInstanceOf(Error);
    ctx = newContext();
    ctx.set("clientIP", 12345);
    expect(IsIPInList(ctx, [ip, list])[0]).toBe(-1);
    expect(IsIPInList(newContext(), [ip, list])[0]).toBe(-1);
  });

  it("IsIPInList", () => {
    const blocklist = new IPListSpec({ purpose: "blocklist", list: ["1.2.3.4"] });
    const whitelist = new IPListSpec({ purpose: "whitelist", list: ["10.0.0.1"] });
    const cases: [string, IPListSpec, number][] = [
      ["1.2.3.4", blocklist, 1], ["5.6.7.8", blocklist, -1], ["10.0.0.1", whitelist, 1], ["5.6.7.8", whitelist, -1],
    ];
    for (const [addr, list, want] of cases) {
      const ctx = newContext();
      ctx.set("clientIP", addr);
      expect(IsIPInList(ctx, [at("client-ip", "clientIP"), list])[0]).toBe(want);
    }
  });

  it("sameIP", () => {
    const cases: [string, string, boolean][] = [
      ["10.0.0.1", "10.0.0.1", true],
      ["10.0.0.1", "::ffff:10.0.0.1", true],
      ["2001:DB8::1", "2001:db8::1", true],
      ["10.0.0.1", "10.0.0.2", false],
      ["", "", false],
      ["10.0.0.1", "", false],
      ["localhost", "localhost", true],
      ["localhost", "127.0.0.1", false],
    ];
    for (const [a, b, want] of cases) expect({ a, b, got: sameIP(a, b) }).toEqual({ a, b, got: want });
    const ctx = newContext();
    const block = new IPListSpec({ purpose: "block", list: ["10.0.0.1"] });
    expect(IsIPInList(ctx, [block, inp("client-ip", "::ffff:10.0.0.1")])[0]).toBe(1);
    expect(IsIPInList(ctx, [inp("list", [""]), inp("client-ip", "")])[0]).toBe(-1);
  });

  // Extra cases for the hand-written netip parser (Go gets these from net/netip).
  it("sameIP parser edges", () => {
    expect(sameIP("::1", "0:0:0:0:0:0:0:1")).toBe(true);
    expect(sameIP("::ffff:0a00:0001", "10.0.0.1")).toBe(true);
    expect(sameIP("010.0.0.1", "10.0.0.1")).toBe(false); // leading zero is not an IPv4 address
    expect(sameIP("1:2:3:4:5:6:7:8", "1:2:3:4:5:6:7:8")).toBe(true);
    expect(sameIP("1::2::3", "1:0:0:0:0:0:0:2")).toBe(false);
    expect(sameIP("fe80::1%eth0", "fe80::1")).toBe(false);
  });

  it("IsOwner rule", () => {
    const ctx = newContext();
    ctx.set("user", new TestUser({ id: "u1" }));
    ctx.set("userID", "u1");
    ctx.set("resourceOwner", "u1");
    ctx.set("otherOwner", "u2");
    const user = at("user", "user");
    const userID = at("user-id", "userID");
    const owner = at("resource-owner", "resourceOwner");
    const other = at("resource-owner", "otherOwner");
    checkTable(IsOwner, ctx, [
      { name: "owner", specs: [new OwnerSpec(), user, userID, owner], want: 1, wantErr: false },
      { name: "not owner", specs: [user, userID, other], want: -1, wantErr: false },
      { name: "no user", specs: [userID, owner], want: -1, wantErr: false },
      { name: "user-id missing", specs: [user, owner], want: -1, wantErr: true },
      { name: "resource-owner missing", specs: [user, userID], want: -1, wantErr: true },
    ]);
  });

  // Go json.Number is a string here; Go int64(9007199254740993) is a bigint.
  it("IsOwner ID types", () => {
    const ctx = newContext();
    const user = inp("user", new TestUser({ id: "5" }));
    const big = 9007199254740993n;
    const cases: [string, unknown, unknown, number, boolean][] = [
      ["int64 = int64", 5, 5, 1, false],
      ["int64 = string", 5, "5", 1, false],
      ["string = int64", "5", 5, 1, false],
      ["int64 = json.Number", 5, "5", 1, false],
      ["json.Number = string", "5", "5", 1, false],
      ["big int64 = string", big, "9007199254740993", 1, false],
      ["big int64 != neighbour json.Number", big, "9007199254740992", -1, false],
      ["int64 != other int64", 5, 6, -1, false],
      ["int64 != other string", 5, "6", -1, false],
      ["int != other json.Number", 5, "6", -1, false],
      ["string case differs", "u1", "U1", -1, false],
      ["leading zero is not 5", 5, "05", -1, false],
      ["decimal text is not 5", 5, "5.0", -1, false],
      ["exponent text is not 5", 5, "5e0", -1, false],
      ["spaces are not trimmed", 5, " 5", -1, false],
      ["nil both", null, null, -1, false],
      ["empty both", "", "", -1, false],
      ["nil vs empty", null, "", -1, false],
      ["nil vs 0", null, 0, -1, false],
      ["bool id", true, "true", -1, true],
      ["bool owner", "true", true, -1, true],
    ];
    for (const [name, id, own, want, wantErr] of cases) {
      const [got, ev] = IsOwner(ctx, [user, inp("user-id", id), inp("resource-owner", own)]);
      const isErr = ev instanceof Error;
      expect({ name, got, isErr, nilEv: wantErr || ev === null }).toEqual({ name, got: want, isErr: wantErr, nilEv: true });
    }
  });

  it("IsOwner", () => {
    const specs: Specs = [new OwnerSpec(), at("user", "user"), at("user-id", "userID"), at("resource-owner", "resourceOwner")];
    const cases: [unknown, string, string, number][] = [
      [new TestUser({ id: "u1" }), "u1", "u1", 1],
      [new TestUser({ id: "u1" }), "u1", "u2", -1],
      [null, "", "u1", -1],
    ];
    for (const [user, uid, ro, want] of cases) {
      const ctx = newContext();
      ctx.set("user", user);
      ctx.set("userID", uid);
      ctx.set("resourceOwner", ro);
      expect(IsOwner(ctx, specs)[0]).toBe(want);
    }
    expect(IsOwner(newContext(), [new OwnerSpec(), at("user", "user")])).toEqual([-1, null]);
  });

  it("IsRateLimited rule", () => {
    const ctx = newContext();
    ctx.set("rateLimiter", new MockLimiter({ "1.2.3.4": true }));
    ctx.set("badLimiter", "not-a-limiter");
    const limiter = at("rate-limiter", "rateLimiter");
    checkTable(IsRateLimited, ctx, [
      { name: "limited", specs: [limiter, inp("client-ip", "1.2.3.4")], want: 1, wantErr: false },
      { name: "not limited", specs: [limiter, inp("client-ip", "5.6.7.8")], want: -1, wantErr: false },
      { name: "limiter missing", specs: [inp("client-ip", "1.2.3.4")], want: -1, wantErr: false },
      { name: "limiter wrong type", specs: [at("rate-limiter", "badLimiter")], want: -1, wantErr: true },
      { name: "client-ip missing", specs: [limiter], want: -1, wantErr: true },
    ]);
  });

  it("IsRateLimited branches", () => {
    const specs: Specs = [at("rate-limiter", "rateLimiter"), at("client-ip", "clientIP")];
    let ctx = newContext();
    ctx.set("clientIP", "1.2.3.4");
    ctx.set("rateLimiter", "not-a-limiter");
    const [got, ev] = IsRateLimited(ctx, specs);
    expect(got).toBe(-1);
    expect(ev).toBeInstanceOf(Error);

    ctx = newContext();
    ctx.set("clientIP", "1.2.3.4");
    expect(IsRateLimited(ctx, specs)).toEqual([-1, null]);

    ctx = newContext();
    ctx.set("rateLimiter", new MockLimiter({ "1.2.3.4": true }));
    ctx.set("clientIP", 12345);
    expect(IsRateLimited(ctx, specs)[0]).toBe(-1);
  });

  it("IsRateLimited", () => {
    const limiter = new MockLimiter({ "1.2.3.4": true });
    for (const [addr, want] of [["1.2.3.4", 1], ["5.6.7.8", -1]] as [string, number][]) {
      const ctx = newContext();
      ctx.set("clientIP", addr);
      ctx.set("rateLimiter", limiter);
      expect(IsRateLimited(ctx, [at("rate-limiter", "rateLimiter"), at("client-ip", "clientIP")])[0]).toBe(want);
    }
  });

  it("scalarArg", () => {
    const ctx = newContext();
    const one = (v: unknown): Specs => [inp("id", v)];
    const call = (specs: Specs): [string, boolean] => {
      try { return [scalarArg(ctx, specs, "id"), false]; } catch { return ["", true]; }
    };
    expect(call([])).toEqual(["", true]);
    expect(call(one(null))).toEqual(["", false]);
    expect(call(one(["a"]))).toEqual(["", true]);
    expect(call(one("u1"))).toEqual(["u1", false]);
    expect(call(one(5))).toEqual(["5", false]);
    expect(call(one("5"))).toEqual(["5", false]); // Go json.Number("5")
  });

  // Go's distinct integer kinds (int8, uint64, uintptr, named types, ...) and
  // float32 have no TS counterpart; the number, bigint and string cases remain.
  it("scalarForm", () => {
    const cases: [unknown, string, boolean][] = [
      ["u1", "u1", true],
      ["", "", true],
      ["42", "42", true],
      [5, "5", true],
      [-5, "-5", true],
      [9007199254740993n, "9007199254740993", true],
      [18446744073709551615n, "18446744073709551615", true],
      [1234567, "1234567", true],
      [5.5, "5.5", true],
      [1e21, "1000000000000000000000", true],
      [1e-7, "0.0000001", true],
      [-1.5e-7, "-0.00000015", true],
      [null, "", false],
      [true, "", false],
      [["5"], "", false],
      [{}, "", false],
    ];
    for (const [v, want, ok] of cases) expect({ v, r: scalarForm(v) }).toEqual({ v, r: [want, ok] });
  });

  it("SpecName and Validate", () => {
    expect(new HeaderSpec().specName()).toBe("HeaderSpec");
    expect(() => new HeaderSpec({ header: "" }).validate()).toThrow("HeaderSpec: header is required");
    expect(() => new HeaderSpec({ header: "X-Test" }).validate()).not.toThrow();
    expect(new IPListSpec().specName()).toBe("IPListSpec");
    expect(() => new IPListSpec({ purpose: "" }).validate()).toThrow("IPListSpec: Purpose is required");
    expect(() => new IPListSpec({ purpose: "blocklist" }).validate()).not.toThrow();
    expect(new OwnerSpec().specName()).toBe("OwnerSpec");
    expect(() => new OwnerSpec().validate()).not.toThrow();
    expect(new RoleSpec().specName()).toBe("RoleSpec");
    expect(() => new RoleSpec({ role: "" }).validate()).toThrow("RoleSpec: Role is required");
    expect(() => new RoleSpec({ role: "admin" }).validate()).not.toThrow();
  });

  // Go's typed nil (*T)(nil) / map(nil) has no TS counterpart; both are null here.
  it("typed nil user", () => {
    const ctx = newContext();
    for (const user of [null, undefined]) {
      expect(IsAuthenticated(ctx, [inp("user", user)])[0]).toBe(-1);
      expect(IsInRole(ctx, [inp("user", user), inp("user-role", "admin"), inp("role", "admin")])[0]).toBe(-1);
      expect(IsOwner(ctx, [inp("user", user), inp("user-id", "1"), inp("resource-owner", "1")])[0]).toBe(-1);
    }
    const real = new NilUserClaims("1");
    expect(IsAuthenticated(ctx, [inp("user", real)])[0]).toBe(1);
    expect(IsOwner(ctx, [inp("user", real), inp("user-id", "1"), inp("resource-owner", "1")])[0]).toBe(1);
    expect(isNilValue(null)).toBe(true);
    expect(isNilValue(0)).toBe(false);
  });
});
