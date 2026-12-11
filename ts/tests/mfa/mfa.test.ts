import { describe, it, expect, afterEach, vi } from "vitest";
import { fileURLToPath } from "node:url";
import { createHmac } from "node:crypto";
import * as OTPAuth from "otpauth";
import { newContext, registryCheck, InSpec, OutSpec, type Context, type Spec, type Specs } from "toulmin";
import { CheckTotp, Funcs, GenerateBackupCodes, HashBackupCode, NewTotpSecret } from "../../src/mfa/index.js";
import { deps } from "../../src/mfa/deps.js";
import {
  backupHash,
  decryptSecret,
  encryptSecret,
  keyInputs,
  masterKey,
  matchStep,
  newGCM,
  normalizeBackupCode,
  secretAAD,
  subKey,
  totpCode,
} from "../../src/mfa/totp.js";

const dir = fileURLToPath(new URL("../../src/mfa", import.meta.url));
const testKeyEnv = "TANGOSTD_MFA_TEST_KEY";
const testKey = "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f";

const inp = (name: string, v: unknown) => new InSpec({ name, value: v });
const out = (name: string) => new OutSpec({ name, path: [name] });
const badOut = (name: string) => new OutSpec({ name });
const keySpecs = (...rest: Spec[]): Specs => [inp("key-env", testKeyEnv), inp("domain", "nisabit"), ...rest];
const without = (all: Specs, i: number): Specs => [...all.slice(0, i), ...all.slice(i + 1)];
const nameOf = (s: Spec) => s.specName();

function missingInputs(fn: (ctx: Context, specs: Specs) => void, all: Specs): void {
  all.forEach((s, i) => expect(() => fn(newContext(), without(all, i)), `without ${nameOf(s)}`).toThrow());
}

describe("mfa", () => {
  const saved = { ...deps };
  afterEach(() => {
    vi.unstubAllEnvs();
    deps.now = saved.now;
    deps.randomBytes = saved.randomBytes;
  });

  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("backup codes", () => {
    vi.stubEnv(testKeyEnv, testKey);
    const ctx = newContext();
    GenerateBackupCodes(ctx, keySpecs(inp("user-id", 5), out("codes"), out("hashes")));
    const codes = ctx.get("codes") as string[];
    const hashes = ctx.get("hashes") as string[];
    expect(codes.length).toBe(10);
    expect(hashes.length).toBe(10);
    const seen = new Set<string>();
    codes.forEach((code, i) => {
      expect(code.length === 11 && code[5] === "-" && !seen.has(code), code).toBe(true);
      seen.add(code);
      HashBackupCode(ctx, keySpecs(inp("user-id", 5), inp("code", " " + code.toUpperCase() + "\t"), out("hash")));
      expect(ctx.get("hash"), "hash must ignore case and spacing").toBe(hashes[i]);
      HashBackupCode(ctx, keySpecs(inp("user-id", 6), inp("code", code), out("hash")));
      expect(ctx.get("hash"), "hash must be bound to the user").not.toBe(hashes[i]);
    });
    const gen = keySpecs(inp("user-id", 5));
    const hash = keySpecs(inp("user-id", 5), inp("code", "x"));
    missingInputs(GenerateBackupCodes, gen);
    missingInputs(HashBackupCode, hash);
    expect(() => HashBackupCode(ctx, keySpecs(inp("user-id", 5), inp("code", 1)))).toThrow();
    expect(() => GenerateBackupCodes(ctx, [...gen, badOut("codes")])).toThrow();
    vi.stubEnv(testKeyEnv, "");
    expect(() => GenerateBackupCodes(ctx, gen)).toThrow();
    expect(() => HashBackupCode(ctx, hash)).toThrow();
  });

  it("backupHash", () => {
    const key = Buffer.from("k");
    const want = createHmac("sha256", key).update("42:abcd").digest("hex");
    expect(backupHash(key, 42, "abcd")).toBe(want);
    expect(backupHash(key, 43, "abcd")).not.toBe(want);
    expect(backupHash(key, 42, "abce")).not.toBe(want);
  });

  it("CheckTotp", () => {
    vi.stubEnv(testKeyEnv, testKey);
    const ctx = newContext();
    const raw = Buffer.from("12345678901234567890");
    const enc = encryptSecret(testKeyEnv, "nisabit", 42, raw);
    const fixed = new Date(1_800_000_000 * 1000);
    deps.now = () => fixed;
    const step = Math.floor(1_800_000_000 / 30);
    const check = (uid: number, code: string, last: number): [boolean, number] => {
      CheckTotp(ctx, keySpecs(inp("user-id", uid), inp("secret-enc", enc), inp("code", code), inp("last-used-step", last), out("failed"), out("step")));
      return [ctx.get("failed") as boolean, ctx.get("step") as number];
    };
    for (const off of [-1, 0, 1]) {
      const c = totpCode(raw, step + off);
      expect(check(42, " " + c.slice(0, 3) + " " + c.slice(3), 0), `offset ${off}`).toEqual([false, step + off]);
    }
    expect(check(42, totpCode(raw, step + 2), 0), "codes outside the window must fail").toEqual([true, 0]);
    expect(check(42, totpCode(raw, step), step)[0], "replay must fail").toBe(true);
    for (const bad of ["12a456", "12345", "1234567"]) expect(check(42, bad, 0)[0], bad).toBe(true);
    expect(() => check(43, totpCode(raw, step), 0), "a secret moved to another user must not decrypt").toThrow();
    const all = keySpecs(inp("user-id", 42), inp("secret-enc", enc), inp("code", "000000"), inp("last-used-step", 0));
    all.forEach((s, i) => expect(() => CheckTotp(ctx, without(all, i)), `without ${nameOf(s)}`).toThrow());
    expect(() => CheckTotp(ctx, [...all, badOut("failed")])).toThrow();
    vi.stubEnv(testKeyEnv, "ab".repeat(32));
    expect(() => check(42, totpCode(raw, step), 0), "a different key must not decrypt").toThrow();
  });

  it("decryptSecret", () => {
    vi.stubEnv(testKeyEnv, testKey);
    const enc = encryptSecret(testKeyEnv, "nisabit", 7, Buffer.from("raw"));
    expect(decryptSecret(testKeyEnv, "nisabit", 7, enc).toString()).toBe("raw");
    expect(() => decryptSecret(testKeyEnv, "other", 7, enc)).toThrow();
    expect(() => decryptSecret(testKeyEnv, "nisabit", 7, "v2:abc")).toThrow("mfa: unknown totp secret format");
    expect(() => decryptSecret(testKeyEnv, "nisabit", 7, "v1:!!!")).toThrow();
    expect(() => decryptSecret(testKeyEnv, "nisabit", 7, "v1:" + Buffer.from("short").toString("base64"))).toThrow("mfa: totp secret too short");
    vi.stubEnv(testKeyEnv, "abcd");
    expect(() => decryptSecret(testKeyEnv, "nisabit", 7, enc)).toThrow();
    expect(() => encryptSecret(testKeyEnv, "nisabit", 7, Buffer.from("raw"))).toThrow();
  });

  it("GenerateBackupCodes skips duplicates", () => {
    vi.stubEnv(testKeyEnv, testKey);
    const chunks: number[] = new Array(14).fill(0);
    for (let i = 1; i <= 10; i++) chunks.push(...new Array(7).fill(i));
    let pos = 0;
    // Go swaps rand.Reader for this byte stream.
    deps.randomBytes = (n) => {
      const b = Uint8Array.from(chunks.slice(pos, pos + n));
      pos += n;
      return b;
    };
    const ctx = newContext();
    GenerateBackupCodes(ctx, keySpecs(inp("user-id", 1), out("codes")));
    const codes = ctx.get("codes") as string[];
    expect(codes.length).toBe(10);
    expect(codes[0]).toBe("aaaaa-aaaaa");
    expect(codes[1]).not.toBe(codes[0]);
  });

  it("keyInputs", () => {
    expect(() => keyInputs(newContext(), [inp("domain", "nisabit")])).toThrow();
    expect(() => keyInputs(newContext(), [inp("key-env", testKeyEnv)])).toThrow();
    expect(keyInputs(newContext(), keySpecs())).toEqual({ keyEnv: testKeyEnv, domain: "nisabit" });
  });

  it("masterKey", () => {
    const cases: [string, string, string, boolean][] = [
      ["valid", " " + testKey + " ", testKey, false],
      ["unset", "", "", true],
      ["not hex", "zz", "", true],
      ["short", "0001", "", true],
    ];
    for (const [name, value, want, wantErr] of cases) {
      vi.stubEnv(testKeyEnv, value);
      if (wantErr) expect(() => masterKey(testKeyEnv), name).toThrow(`mfa: ${testKeyEnv} must be 64 hex characters (32 bytes)`);
      else expect(masterKey(testKeyEnv).toString("hex"), name).toBe(want);
    }
  });

  it("matchStep", () => {
    const key = Buffer.from("12345678901234567890");
    const cases: [string, string, number, number, number][] = [
      ["current step", totpCode(key, 100), 100, 0, 100],
      ["previous step", totpCode(key, 99), 100, 0, 99],
      ["next step", totpCode(key, 101), 100, 0, 101],
      ["replayed step", totpCode(key, 99), 100, 99, -1],
      ["outside window", totpCode(key, 97), 100, 0, -1],
      ["wrong code", "abcdef", 100, 0, -1],
    ];
    for (const [name, code, cur, lastUsed, want] of cases) expect(matchStep(key, code, cur, lastUsed), name).toBe(want);
  });

  it("newGCM", () => {
    vi.stubEnv(testKeyEnv, "");
    expect(() => newGCM(testKeyEnv, "nisabit")).toThrow();
    vi.stubEnv(testKeyEnv, testKey);
    const g = newGCM(testKeyEnv, "nisabit");
    expect([g.nonceSize, g.overhead]).toEqual([12, 16]);
  });

  it("NewTotpSecret", () => {
    vi.stubEnv(testKeyEnv, testKey);
    const ctx = newContext();
    const args: Specs = [inp("user-id", 42), inp("account-name", "a@b.c"), inp("issuer", "nisabit")];
    NewTotpSecret(ctx, keySpecs(...args, out("secret"), out("secret-enc"), out("otpauth-uri")));
    const secret = ctx.get("secret") as string;
    const enc = ctx.get("secret-enc") as string;
    const uri = ctx.get("otpauth-uri") as string;
    expect(enc.startsWith("v1:") && !enc.includes(secret), "secret must be stored encrypted").toBe(true);
    const u = new URL(uri);
    expect(u.protocol).toBe("otpauth:");
    expect(u.host).toBe("totp");
    expect(decodeURIComponent(u.pathname)).toBe("/nisabit:a@b.c");
    const q = u.searchParams;
    expect([q.get("secret"), q.get("issuer"), q.get("digits"), q.get("period"), q.get("algorithm")]).toEqual([secret, "nisabit", "6", "30", "SHA1"]);
    expect(uri).toBe(`otpauth://totp/nisabit:a@b.c?algorithm=SHA1&digits=6&issuer=nisabit&period=30&secret=${secret}`);
    expect(/^[A-Z2-7]+$/.test(secret)).toBe(true);
    expect(OTPAuth.Secret.fromBase32(secret).bytes.length).toBe(20);
    const all = keySpecs(...args);
    all.forEach((s, i) => expect(() => NewTotpSecret(ctx, without(all, i)), `without ${nameOf(s)}`).toThrow());
    expect(() => NewTotpSecret(ctx, keySpecs(inp("user-id", 0), args[1], args[2]))).toThrow("mfa: user id required");
    for (const bad of ["secret", "secret-enc", "otpauth-uri"]) {
      expect(() => NewTotpSecret(ctx, keySpecs(args[0], args[1], args[2], badOut(bad))), bad).toThrow();
    }
    vi.stubEnv(testKeyEnv, "");
    expect(() => NewTotpSecret(ctx, keySpecs(...args))).toThrow();
  });

  it("otpauth-uri escaping matches Go url.PathEscape / Values.Encode", () => {
    vi.stubEnv(testKeyEnv, testKey);
    const ctx = newContext();
    NewTotpSecret(ctx, keySpecs(inp("user-id", 1), inp("account-name", "a b/c"), inp("issuer", "My App&Co"), out("secret"), out("otpauth-uri")));
    const secret = ctx.get("secret") as string;
    expect(ctx.get("otpauth-uri")).toBe(
      `otpauth://totp/My%20App&Co:a%20b%2Fc?algorithm=SHA1&digits=6&issuer=My+App%26Co&period=30&secret=${secret}`,
    );
  });

  it("normalizeBackupCode", () => {
    const cases: Record<string, string> = { " ABCD-EFGH ": "abcdefgh", "ab cd\tef": "abcdef", "": "" };
    for (const [i, want] of Object.entries(cases)) expect(normalizeBackupCode(i), i).toBe(want);
  });

  it("secretAAD", () => {
    expect(secretAAD("nisabit", 42).toString()).toBe("nisabit-totp-secret:42");
  });

  it("subKey", () => {
    vi.stubEnv(testKeyEnv, "bad");
    expect(() => subKey(testKeyEnv, "nisabit", "totp-secret v1")).toThrow();
    vi.stubEnv(testKeyEnv, testKey);
    const want = createHmac("sha256", Buffer.from(testKey, "hex")).update("nisabit mfa totp-secret v1").digest();
    expect(subKey(testKeyEnv, "nisabit", "totp-secret v1").equals(want)).toBe(true);
  });

  it("totpCode", () => {
    const key = Buffer.from("12345678901234567890");
    const cases: [number, string][] = [
      [59, "287082"],
      [1111111109, "081804"],
      [1111111111, "050471"],
      [1234567890, "005924"],
      [2000000000, "279037"],
      [20000000000, "353130"],
    ];
    for (const [ts, want] of cases) expect(totpCode(key, Math.floor(ts / 30)), `t=${ts}`).toBe(want);
  });
});
