import { describe, it, expect, afterEach } from "vitest";
import { fileURLToPath } from "node:url";
import { createCipheriv } from "node:crypto";
import * as OTPAuth from "otpauth";
import { newContext, registryCheck, InSpec, OutSpec, type Specs } from "toulmin";
import { Decrypt, Encrypt, Funcs, GenerateOTP, HashToken, VerifyOTP } from "../../src/crypto/index.js";
import { deps } from "../../src/crypto/deps.js";

const dir = fileURLToPath(new URL("../../src/crypto", import.meta.url));
const key = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

function seal(plain: string): Buffer {
  const nonce = Buffer.alloc(12);
  const c = createCipheriv("aes-256-gcm", Buffer.from(key, "hex"), nonce);
  const body = Buffer.concat([c.update(plain, "utf8"), c.final()]);
  return Buffer.concat([nonce, body, c.getAuthTag()]);
}

describe("crypto", () => {
  const savedRandom = deps.randomBytes;
  afterEach(() => {
    deps.randomBytes = savedRandom;
  });

  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("Decrypt", () => {
    const good = seal("secret").toString("base64");
    const ctx = newContext();
    Decrypt(ctx, [
      new InSpec({ name: "ciphertext", value: good }),
      new InSpec({ name: "key", value: key }),
      new OutSpec({ name: "plaintext", path: ["p"] }),
    ]);
    expect(ctx.get("p")).toBe("secret");
    const short = Buffer.from("abc").toString("base64");
    const tampered = Buffer.concat([seal("secret"), Buffer.from([0])]).toString("base64");
    const cases: [unknown, unknown][] = [
      [null, key],
      [good, null],
      ["!!!", key],
      [good, "zz"],
      [good, "0011"],
      [short, key],
      [tampered, key],
    ];
    cases.forEach(([c, k], i) => {
      const s: Specs = [];
      if (c !== null) s.push(new InSpec({ name: "ciphertext", value: c }));
      if (k !== null) s.push(new InSpec({ name: "key", value: k }));
      expect(() => Decrypt(ctx, s), `case ${i}`).toThrow();
    });
  });

  it("Decrypt: ciphertext too short", () => {
    const ctx = newContext();
    const short = Buffer.from("abc").toString("base64");
    expect(() => Decrypt(ctx, [new InSpec({ name: "ciphertext", value: short }), new InSpec({ name: "key", value: key })])).toThrow(
      "ciphertext too short",
    );
  });

  it("Encrypt", () => {
    const ctx = newContext();
    Encrypt(ctx, [
      new InSpec({ name: "plaintext", value: "hello" }),
      new InSpec({ name: "key", value: key }),
      new OutSpec({ name: "ciphertext", path: ["c"] }),
    ]);
    const c = ctx.get("c");
    expect(typeof c === "string" && c !== "").toBe(true);
    Decrypt(ctx, [
      new InSpec({ name: "ciphertext", path: ["c"] }),
      new InSpec({ name: "key", value: key }),
      new OutSpec({ name: "plaintext", path: ["p"] }),
    ]);
    expect(ctx.get("p")).toBe("hello");
    const bad: Specs[] = [
      [],
      [new InSpec({ name: "plaintext", value: "x" })],
      [new InSpec({ name: "plaintext", value: "x" }), new InSpec({ name: "key", value: "zz" })],
      [new InSpec({ name: "plaintext", value: "x" }), new InSpec({ name: "key", value: "0011" })],
    ];
    bad.forEach((s, i) => expect(() => Encrypt(ctx, s), `case ${i}`).toThrow());
    // Go swaps rand.Reader for an empty reader; here the random source fails.
    deps.randomBytes = () => {
      throw new Error("entropy unavailable");
    };
    expect(() => Encrypt(ctx, [new InSpec({ name: "plaintext", value: "x" }), new InSpec({ name: "key", value: key })])).toThrow();
  });

  it("GenerateOTP", () => {
    const ctx = newContext();
    const issuer = new InSpec({ name: "issuer", value: "ACME" });
    const account = new InSpec({ name: "account-name", value: "user@example.com" });
    GenerateOTP(ctx, [issuer, account, new OutSpec({ name: "secret", path: ["s"] }), new OutSpec({ name: "url", path: ["u"] })]);
    const s = ctx.get("s") as string;
    const u = ctx.get("u") as string;
    expect(s).not.toBe("");
    expect(u.startsWith("otpauth://totp/")).toBe(true);
    expect(u).toBe(`otpauth://totp/ACME:user@example.com?algorithm=SHA1&digits=6&issuer=ACME&period=30&secret=${s}`);
    const bad: Specs[] = [
      [],
      [issuer],
      [new InSpec({ name: "issuer", value: "" }), account],
      [issuer, account, new OutSpec({ name: "secret" })],
    ];
    bad.forEach((sp, i) => expect(() => GenerateOTP(ctx, sp), `case ${i}`).toThrow());
  });

  it("HashToken", () => {
    const ctx = newContext();
    HashToken(ctx, [new InSpec({ name: "token", value: "abc" }), new OutSpec({ name: "hash", path: ["h"] })]);
    expect(ctx.get("h")).toBe("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    expect(() => HashToken(ctx, [])).toThrow();
  });

  it("VerifyOTP", () => {
    const secret = "JBSWY3DPEHPK3PXP";
    const code = new OTPAuth.TOTP({ secret: OTPAuth.Secret.fromBase32(secret) }).generate();
    const ctx = newContext();
    const sec = new InSpec({ name: "secret", value: secret });
    expect(VerifyOTP(ctx, [new InSpec({ name: "code", value: code }), sec])).toEqual([1, null]);
    const bad: Specs[] = [[], [new InSpec({ name: "code", value: code })], [new InSpec({ name: "code", value: "abcdef" }), sec]];
    bad.forEach((s, i) => {
      const [v, ev] = VerifyOTP(ctx, s);
      expect(v, `case ${i}`).toBe(-1);
      expect(ev, `case ${i}`).not.toBeNull();
    });
  });
});
