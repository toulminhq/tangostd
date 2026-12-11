import { describe, it, expect, afterEach, vi } from "vitest";
import { fileURLToPath } from "node:url";
import { createHash, createHmac } from "node:crypto";
import bcrypt from "bcryptjs";
import { newContext, registryCheck, InSpec, OutSpec, type Specs } from "toulmin";
import {
  configure,
  DummyHash,
  ErrNoPasswordHash,
  Funcs,
  GenerateResetToken,
  HashPassword,
  HashRefreshToken,
  IssueToken,
  NewOpaqueToken,
  RefreshRotate,
  RefreshToken,
  VerifyPassword,
  VerifyToken,
} from "../../src/auth/index.js";
import { claimsToMap, decodeJSONNumber, JsonNumber, plainNumbers } from "../../src/auth/claims.js";
import { currentConfig, jwtSecret, minSecretLen } from "../../src/auth/config.js";
import { parseToken, refreshTokenHash, refreshTyp, signToken } from "../../src/auth/jwt.js";
import { defaultCost, errHashTooShort, errMismatchedHashAndPassword } from "../../src/auth/password.js";

const dir = fileURLToPath(new URL("../../src/auth", import.meta.url));
const testSecret = "test-secret-test-secret-test-secret-xx";
const minute = 60_000;
const hour = 60 * minute;

/** useJWTConfig sets JWT_SECRET and a 1m access / 1h refresh Config (reset in afterEach). */
function useJWTConfig(): void {
  vi.stubEnv("JWT_SECRET", testSecret);
  configure({ secretEnv: "JWT_SECRET", accessTTL: minute, refreshTTL: hour });
}

/** hsToken signs claims with HMAC directly (Go tests: jwt.NewWithClaims(...).SignedString). */
function hsToken(alg: "HS256" | "HS512", claims: Record<string, unknown>, secret: string): string {
  const b64 = (s: string) => Buffer.from(s).toString("base64url");
  const input = b64(JSON.stringify({ alg, typ: "JWT" })) + "." + b64(JSON.stringify(claims));
  const sig = createHmac(alg === "HS256" ? "sha256" : "sha512", secret).update(input).digest("base64url");
  return input + "." + sig;
}

/** num reads a claim as JsonNumber source text. */
function num(v: unknown): string | undefined {
  return v instanceof JsonNumber ? v.raw : undefined;
}

describe("auth", () => {
  afterEach(() => {
    configure({});
    vi.unstubAllEnvs();
  });

  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("claimsToMap", () => {
    expect(claimsToMap(null)).toEqual({});
    expect(claimsToMap(undefined)).toEqual({});
    const m = claimsToMap({ user_id: 7, email: "e" });
    expect(num(m["user_id"])).toBe("7");
    expect(m["email"]).toBe("e");
    expect(() => claimsToMap(() => 1)).toThrow("json: unsupported type: func");
    expect(() => claimsToMap({ ch: Symbol("x") })).toThrow("json: unsupported type: symbol");
    expect(() => claimsToMap("just a string")).toThrow("json: cannot unmarshal string into Go value of type jwt.MapClaims");
  });

  it("configure", () => {
    configure({ secretEnv: "A", accessTTL: minute });
    expect(currentConfig()).toEqual({ secretEnv: "A", accessTTL: minute, refreshTTL: 0 });
    configure({ secretEnv: "B" });
    expect(currentConfig()).toEqual({ secretEnv: "B", accessTTL: 0, refreshTTL: 0 });
  });

  it("currentConfig", () => {
    configure({});
    expect(currentConfig()).toEqual({ secretEnv: "", accessTTL: 0, refreshTTL: 0 });
    configure({ secretEnv: "hybrid" });
    const snap = currentConfig();
    configure({ secretEnv: "bearer" });
    expect(snap.secretEnv).toBe("hybrid");
    snap.secretEnv = "changed";
    expect(currentConfig().secretEnv).toBe("bearer");
  });

  it("decodeJSONNumber", () => {
    const m = decodeJSONNumber(`{"id":9007199254740993}`) as Record<string, unknown>;
    expect(num(m["id"])).toBe("9007199254740993");
    expect(() => decodeJSONNumber("nope")).toThrow();
  });

  it("DummyHash", () => {
    expect(bcrypt.getRounds(DummyHash)).toBe(defaultCost);
  });

  it("GenerateResetToken", () => {
    const ctx = newContext();
    GenerateResetToken(ctx, [new OutSpec({ name: "token", path: ["tok"] }), new OutSpec({ name: "hash", path: ["h"] })]);
    expect((ctx.get("tok") as string).length).toBe(64);
    expect(ctx.get("h")).not.toBeUndefined();
  });

  it("HashPassword", () => {
    const ctx = newContext();
    const out = new OutSpec({ name: "hashed-password", path: ["h"] });
    HashPassword(ctx, [new InSpec({ name: "password", value: "s3cret" }), out]);
    expect(bcrypt.compareSync("s3cret", ctx.get("h") as string)).toBe(true);
    expect(() => HashPassword(ctx, [out])).toThrow();
    expect(() => HashPassword(ctx, [new InSpec({ name: "password", value: "x".repeat(73) }), out])).toThrow(
      "bcrypt: password length exceeds 72 bytes",
    );
    expect(() => HashPassword(ctx, [new InSpec({ name: "password", value: "p" }), new OutSpec({ name: "hashed-password" })])).toThrow();
  });

  it("HashRefreshToken", () => {
    const ctx = newContext();
    const out = new OutSpec({ name: "hash", path: ["h"] });
    HashRefreshToken(ctx, [new InSpec({ name: "token", value: "" }), out]);
    expect(ctx.get("h")).toBe("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    HashRefreshToken(ctx, [new InSpec({ name: "token", value: "a" }), out]);
    expect(ctx.get("h")).toBe(refreshTokenHash("a"));
    expect(ctx.get("h")).not.toBe(refreshTokenHash("b"));
    expect(() => HashRefreshToken(ctx, [out])).toThrow();
    expect(() => HashRefreshToken(ctx, [new InSpec({ name: "token", value: "a" }), new OutSpec({ name: "hash" })])).toThrow();
  });

  it("IssueToken: large ID", async () => {
    useJWTConfig();
    const id = 9007199254740993n; // 2^53 + 1: a float64 would round it to ...992
    const ctx = newContext();
    ctx.set("user", { user_id: id, nested: { ids: [id] } });
    await IssueToken(ctx, [new InSpec({ name: "claims", path: ["user"] }), new OutSpec({ name: "access-token", path: ["tok"] })]);
    await VerifyToken(ctx, [new InSpec({ name: "token", value: ctx.get("tok") }), new OutSpec({ name: "claims", path: ["claims"] })]);
    const claims = ctx.get("claims") as Record<string, any>;
    expect(claims["user_id"]).toBe(id);
    expect(claims["nested"]["ids"][0]).toBe(id);
  });

  it("IssueToken", async () => {
    useJWTConfig();
    const ctx = newContext();
    const src = { user_id: 1, email: "a@b.c", role: "admin", org_id: 42 };
    ctx.set("user", src);
    await IssueToken(ctx, [
      new InSpec({ name: "claims", path: ["user"] }),
      new OutSpec({ name: "access-token", path: ["access"] }),
      new OutSpec({ name: "expires-at", path: ["exp"] }),
    ]);
    const exp = ctx.get("exp");
    expect(exp).toBeInstanceOf(Date);
    expect((exp as Date).getTime()).toBeGreaterThan(Date.now());
    expect((exp as Date).getTime()).toBeLessThanOrEqual(Date.now() + minute);
    const claims = await parseToken(ctx.get("access") as string);
    delete claims["exp"];
    const got = plainNumbers(claims) as Record<string, unknown>;
    expect({ user_id: got["user_id"], email: got["email"], role: got["role"], org_id: got["org_id"] }).toEqual(src);

    await expect(IssueToken(ctx, [])).resolves.toBeUndefined();
    await expect(IssueToken(ctx, [new OutSpec({ name: "access-token" })])).rejects.toThrow();
    await expect(IssueToken(ctx, [new OutSpec({ name: "expires-at" })])).rejects.toThrow();
    configure({ secretEnv: "JWT_SECRET" });
    await expect(IssueToken(ctx, [])).rejects.toThrow(/^auth: AccessTTL not configured$/);
  });

  it("jwtSecret", () => {
    expect(() => jwtSecret({ secretEnv: "", accessTTL: 0, refreshTTL: 0 })).toThrow();
    const cfg = { secretEnv: "AUTH_TEST_SECRET", accessTTL: 0, refreshTTL: 0 };
    vi.stubEnv("AUTH_TEST_SECRET", "");
    expect(() => jwtSecret(cfg)).toThrow(/^auth: AUTH_TEST_SECRET not set$/);
    vi.stubEnv("AUTH_TEST_SECRET", "s".repeat(minSecretLen - 1));
    expect(() => jwtSecret(cfg)).toThrow(/^auth: AUTH_TEST_SECRET must be at least 32 bytes$/);
    const s1 = "1".repeat(minSecretLen);
    vi.stubEnv("AUTH_TEST_SECRET", s1);
    expect(jwtSecret(cfg)).toBe(s1);
    const s2 = "2".repeat(minSecretLen);
    vi.stubEnv("AUTH_TEST_SECRET", s2);
    expect(jwtSecret(cfg)).toBe(s2);
  });

  it("NewOpaqueToken", () => {
    const ctx = newContext();
    const specs: Specs = [new OutSpec({ name: "token", path: ["tok"] }), new OutSpec({ name: "hash", path: ["h"] })];
    NewOpaqueToken(ctx, specs);
    const tok = ctx.get("tok") as string;
    expect(tok).toMatch(/^[0-9a-f]{64}$/);
    expect(ctx.get("h")).toBe(createHash("sha256").update(tok).digest("hex"));
    NewOpaqueToken(ctx, specs);
    expect(ctx.get("tok")).not.toBe(tok);
    expect(() => NewOpaqueToken(ctx, [new OutSpec({ name: "token" })])).toThrow();
    expect(() => NewOpaqueToken(ctx, [new OutSpec({ name: "hash" })])).toThrow();
  });

  it("parseToken requires exp", async () => {
    useJWTConfig();
    await expect(parseToken(hsToken("HS256", { user_id: 1 }, testSecret))).rejects.toThrow();
  });

  it("parseToken", async () => {
    useJWTConfig();
    const [tok] = await signToken(currentConfig(), minute, "AccessTTL", { role: "admin" });
    expect((await parseToken(tok))["role"]).toBe("admin");

    const now = Math.floor(Date.now() / 1000);
    const bad = [
      "garbage.not.jwt",
      // alg=none, payload {"user_id":1}, empty signature.
      "eyJhbGciOiJub25lIiwidHlwIjoiSldUIn0.eyJ1c2VyX2lkIjoxfQ.",
      hsToken("HS256", { a: 1, exp: now + 60 }, "other-secret"),
      hsToken("HS256", { exp: now - 60 }, testSecret),
      hsToken("HS512", { a: 1, exp: now + 60 }, testSecret),
    ];
    for (const b of bad) {
      await expect(parseToken(b), b).rejects.toThrow();
    }

    configure({});
    await expect(parseToken(tok)).rejects.toThrow();
  });

  it("plainNumbers", () => {
    const got = plainNumbers({
      id: new JsonNumber("9007199254740993"),
      f: new JsonNumber("1.5"),
      big: new JsonNumber("1e30"),
      huge: new JsonNumber("99999999999999999999"),
      list: [new JsonNumber("2"), "s"],
      s: "x",
    });
    expect(got).toEqual({ id: 9007199254740993n, f: 1.5, big: 1e30, huge: 1e20, list: [2, "s"], s: "x" });
  });

  it("RefreshRotate", async () => {
    useJWTConfig();
    const ctx = newContext();
    const claims = { user_id: 9007199254740993n, role: "admin", org_id: 42 };
    const input = (tok: string) => new InSpec({ name: "refresh-token", value: tok });
    const outs = [
      new OutSpec({ name: "claims", path: ["claims"] }),
      new OutSpec({ name: "old-hash", path: ["old"] }),
      new OutSpec({ name: "access-token", path: ["access"] }),
      new OutSpec({ name: "refresh-token", path: ["refresh"] }),
      new OutSpec({ name: "refresh-hash", path: ["refresh-hash"] }),
      new OutSpec({ name: "expires-at", path: ["exp"] }),
    ];
    const [tok] = await signToken(currentConfig(), 2 * hour, "RefreshTTL", claims);

    await expect(RefreshRotate(ctx, [])).rejects.toThrow();
    await expect(RefreshRotate(ctx, [input("garbage.not.jwt")])).rejects.toThrow(/^auth: verify refresh token:/);
    const [access0] = await signToken(currentConfig(), minute, "AccessTTL", claims);
    await expect(RefreshRotate(ctx, [input(access0)])).rejects.toThrow(/^auth: access token used as refresh token$/);

    // Happy path: same claims re-signed, hashes of the old and new tokens.
    await RefreshRotate(ctx, [input(tok), ...outs]);
    expect(ctx.get("claims")).toEqual({ user_id: 9007199254740993n, role: "admin", org_id: 42 });
    expect(ctx.get("old")).toBe(refreshTokenHash(tok));
    const newRefresh = ctx.get("refresh") as string;
    expect(newRefresh).not.toBe(tok);
    expect(ctx.get("refresh-hash")).toBe(refreshTokenHash(newRefresh));
    const exp = ctx.get("exp");
    expect(exp).toBeInstanceOf(Date);
    expect((exp as Date).getTime()).toBeGreaterThanOrEqual(Date.now() + 59 * minute);
    const a = await parseToken(ctx.get("access") as string);
    expect(num(a["user_id"])).toBe("9007199254740993");
    expect(a["typ"]).toBeUndefined();
    const r = await parseToken(newRefresh);
    expect(num(r["org_id"])).toBe("42");
    expect(r["typ"]).toBe(refreshTyp);

    // Output failures, one per output.
    for (let i = 0; i < outs.length; i++) {
      const bad: Specs = [...outs];
      bad[i] = new OutSpec({ name: outs[i]!.name });
      await expect(RefreshRotate(ctx, [input(tok), ...bad]), outs[i]!.name).rejects.toThrow();
    }

    // Signing failures: a TTL removed after the token was issued.
    configure({ secretEnv: "JWT_SECRET", refreshTTL: hour });
    await expect(RefreshRotate(ctx, [input(tok)])).rejects.toThrow(/^auth: issue access token:/);
    configure({ secretEnv: "JWT_SECRET", accessTTL: minute });
    await expect(RefreshRotate(ctx, [input(tok)])).rejects.toThrow(/^auth: issue refresh token:/);
  });

  it("refreshTokenHash", () => {
    expect(refreshTokenHash("")).toBe("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    expect(refreshTokenHash("a")).not.toBe(refreshTokenHash("b"));
  });

  it("RefreshToken", async () => {
    useJWTConfig();
    const ctx = newContext();
    await RefreshToken(ctx, [
      new InSpec({ name: "claims", value: { user_id: 7 } }),
      new OutSpec({ name: "refresh-token", path: ["r"] }),
      new OutSpec({ name: "expires-at", path: ["r-exp"] }),
      new OutSpec({ name: "hash", path: ["r-hash"] }),
    ]);
    const tok = ctx.get("r") as string;
    expect(ctx.get("r-hash")).toBe(refreshTokenHash(tok));
    const exp = ctx.get("r-exp");
    expect(exp).toBeInstanceOf(Date);
    expect((exp as Date).getTime()).toBeGreaterThanOrEqual(Date.now() + 59 * minute);
    expect(num((await parseToken(tok))["user_id"])).toBe("7");

    await expect(RefreshToken(ctx, [new OutSpec({ name: "refresh-token" })])).rejects.toThrow();
    await expect(RefreshToken(ctx, [new OutSpec({ name: "expires-at" })])).rejects.toThrow();
    await expect(RefreshToken(ctx, [new OutSpec({ name: "hash" })])).rejects.toThrow();
    configure({ secretEnv: "JWT_SECRET", accessTTL: minute });
    await expect(RefreshToken(ctx, [])).rejects.toThrow(/^auth: RefreshTTL not configured$/);
  });

  it("signToken", async () => {
    useJWTConfig();
    const cfg = currentConfig();
    const before = Date.now();
    const [tok, exp] = await signToken(cfg, minute, "AccessTTL", { user_id: 5 });
    expect(tok).not.toBe("");
    expect(exp.getTime()).toBeGreaterThanOrEqual(before + minute);
    expect(exp.getTime()).toBeLessThanOrEqual(Date.now() + minute);
    const claims = await parseToken(tok);
    expect(num(claims["user_id"])).toBe("5");
    expect(num(claims["exp"])).toBe(String(Math.floor(exp.getTime() / 1000)));
    expect(claims["jti"]).toMatch(/^[0-9a-f]{32}$/);
    const [tok2] = await signToken(cfg, minute, "AccessTTL", { user_id: 5 });
    expect(tok2).not.toBe(tok);

    await expect(signToken({ secretEnv: "", accessTTL: 0, refreshTTL: 0 }, minute, "AccessTTL", null)).rejects.toThrow();
    await expect(signToken(cfg, 0, "RefreshTTL", null)).rejects.toThrow(/^auth: RefreshTTL not configured$/);
    await expect(signToken(cfg, minute, "AccessTTL", "scalar")).rejects.toThrow(/^auth: marshal claims:/);
  });

  it("signToken typ", async () => {
    useJWTConfig();
    const cfg = currentConfig();
    const [access] = await signToken(cfg, minute, "AccessTTL", null);
    const [refresh] = await signToken(cfg, hour, "RefreshTTL", null);
    expect("typ" in (await parseToken(access))).toBe(false);
    expect((await parseToken(refresh))["typ"]).toBe(refreshTyp);
  });

  it("VerifyPassword", () => {
    const ctx = newContext();
    const hash = bcrypt.hashSync("s3cret", 4);
    const specs = (h: unknown, p: unknown): Specs => [
      new InSpec({ name: "password-hash", value: h }),
      new InSpec({ name: "password", value: p }),
    ];
    expect(VerifyPassword(ctx, specs(hash, "s3cret"))).toEqual([1, null]);
    expect(VerifyPassword(ctx, specs(hash, "wrong"))).toEqual([-1, errMismatchedHashAndPassword]);
    const [v, ev] = VerifyPassword(ctx, specs(DummyHash, "anything"));
    expect(v).toBe(-1);
    expect(ev).not.toBeNull();
    expect(VerifyPassword(ctx, specs("short", "x"))[1]).toBe(errHashTooShort);
    expect(VerifyPassword(ctx, [new InSpec({ name: "password", value: "x" })])).toEqual([-1, ErrNoPasswordHash]);
    expect(VerifyPassword(ctx, specs("", "dummy"))[1]).toBe(ErrNoPasswordHash);
    const [v2, ev2] = VerifyPassword(ctx, specs(42, "x"));
    expect(v2).toBe(-1);
    expect(ev2).toBeInstanceOf(Error);
    expect(ev2).not.toBe(ErrNoPasswordHash);
    const [v3, ev3] = VerifyPassword(ctx, [new InSpec({ name: "password-hash", value: hash })]);
    expect(v3).toBe(-1);
    expect(ev3).toBeInstanceOf(Error);
  });

  it("VerifyToken refuses refresh", async () => {
    useJWTConfig();
    const cfg = currentConfig();
    const [access] = await signToken(cfg, minute, "AccessTTL", { user_id: 9 });
    const [refresh] = await signToken(cfg, hour, "RefreshTTL", { user_id: 9 });
    const out = new OutSpec({ name: "claims", path: ["me"] });
    await VerifyToken(newContext(), [new InSpec({ name: "token", value: access }), out]);
    await expect(VerifyToken(newContext(), [new InSpec({ name: "token", value: refresh }), out])).rejects.toThrow(
      /^auth: refresh token used as access token$/,
    );
  });

  it("VerifyToken", async () => {
    useJWTConfig();
    const [tok] = await signToken(currentConfig(), minute, "AccessTTL", { user_id: 9, role: "user" });
    const ctx = newContext();
    const input = new InSpec({ name: "token", value: tok });
    await VerifyToken(ctx, [input, new OutSpec({ name: "claims", path: ["me"] })]);
    const claims = ctx.get("me") as Record<string, unknown>;
    expect(claims["user_id"]).toBe(9);
    expect(claims["role"]).toBe("user");

    await expect(VerifyToken(ctx, [])).rejects.toThrow();
    await expect(VerifyToken(ctx, [new InSpec({ name: "token", value: "garbage.not.jwt" })])).rejects.toThrow();
    await expect(VerifyToken(ctx, [input, new OutSpec({ name: "claims" })])).rejects.toThrow();
  });
});
