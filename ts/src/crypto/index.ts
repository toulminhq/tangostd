import { createHash } from "node:crypto";
import * as OTPAuth from "otpauth";
import { arg, FuncKind, specsSet, type Context, type Registry, type Specs } from "tangine";
import { tString } from "../internal/check.js";
import { decodeBase64Strict, decodeHexStrict, gcmNonceSize, gcmOpen, gcmSeal, checkAESKey } from "../internal/crypto-codec.js";
import { base32NoPad, goEscapedPath, goPathEscapeQuery } from "../internal/mfa-url.js";
import { deps } from "./deps.js";

/**
 * Encrypt reads plaintext and key (32-byte key, hex, 64 chars) and writes
 * ciphertext = base64(nonce || sealed). The GCM nonce is drawn fresh on every
 * call. It throws on a bad hex key, a key that is not an AES key size, or a
 * nonce read failure.
 */
export function Encrypt(ctx: Context, specs: Specs): void {
  const plaintext = arg(ctx, specs, "plaintext", tString);
  const key = arg(ctx, specs, "key", tString);
  const keyBytes = decodeHexStrict(key);
  checkAESKey(keyBytes);
  const nonce = deps.randomBytes(gcmNonceSize);
  if (nonce.length !== gcmNonceSize) throw new Error("unexpected EOF");
  const sealed = gcmSeal(keyBytes, nonce, Buffer.from(plaintext, "utf8"));
  specsSet(specs, ctx, "ciphertext", sealed.toString("base64"));
}

/**
 * Decrypt reads ciphertext (the base64(nonce || sealed) form Encrypt writes)
 * and key (32-byte hex) and writes plaintext. It throws on a base64 or hex
 * decode error, a bad key size, "ciphertext too short", or a GCM
 * authentication failure (tampering or a wrong key).
 */
export function Decrypt(ctx: Context, specs: Specs): void {
  const ciphertext = arg(ctx, specs, "ciphertext", tString);
  const key = arg(ctx, specs, "key", tString);
  const data = decodeBase64Strict(ciphertext);
  const keyBytes = decodeHexStrict(key);
  checkAESKey(keyBytes);
  if (data.length < gcmNonceSize) throw new Error("ciphertext too short");
  const plaintext = gcmOpen(keyBytes, data.subarray(0, gcmNonceSize), data.subarray(gcmNonceSize));
  specsSet(specs, ctx, "plaintext", plaintext.toString("utf8"));
}

/**
 * GenerateOTP reads issuer and account-name and writes secret (base32 TOTP
 * secret, 20 random bytes, no padding) and url (otpauth://totp/... for a QR
 * code, SHA1, 6 digits, 30 s — the same form as pquerna/otp). An empty issuer
 * or account-name throws, as totp.Generate does.
 */
export function GenerateOTP(ctx: Context, specs: Specs): void {
  const issuer = arg(ctx, specs, "issuer", tString);
  const accountName = arg(ctx, specs, "account-name", tString);
  if (issuer === "") throw new Error("Issuer must be set");
  if (accountName === "") throw new Error("AccountName must be set");
  const raw = deps.randomBytes(20);
  if (raw.length !== 20) throw new Error("unexpected EOF");
  const secret = base32NoPad(raw);
  const query = goPathEscapeQuery({ secret, issuer, period: "30", algorithm: "SHA1", digits: "6" });
  const url = "otpauth://totp" + goEscapedPath("/" + issuer + ":" + accountName) + "?" + query;
  specsSet(specs, ctx, "secret", secret);
  specsSet(specs, ctx, "url", url);
}

/**
 * VerifyOTP reads code (the user's 6-digit code) and secret (the stored
 * base32 secret). It returns +1 when the code is valid now (one 30 s step of
 * skew either way), and -1 with the error "invalid OTP code" as evidence
 * when it is not. A missing or mistyped input is also -1, with that input
 * error as evidence.
 */
export function VerifyOTP(ctx: Context, specs: Specs): [number, unknown] {
  let code: string;
  let secret: string;
  try {
    code = arg(ctx, specs, "code", tString);
    secret = arg(ctx, specs, "secret", tString);
  } catch (e) {
    return [-1, e];
  }
  let ok = false;
  try {
    const totp = new OTPAuth.TOTP({
      secret: OTPAuth.Secret.fromBase32(secret.trim()),
      algorithm: "SHA1",
      digits: 6,
      period: 30,
    });
    ok = totp.validate({ token: code.trim(), window: 1 }) !== null;
  } catch {
    ok = false;
  }
  if (!ok) return [-1, new Error("invalid OTP code")];
  return [1, null];
}

/**
 * HashToken writes the SHA-256 of token as 64 lowercase hex characters to
 * hash. Reset, verification and opaque session tokens are stored only as
 * this hash and looked up by hashing the presented token.
 */
export function HashToken(ctx: Context, specs: Specs): void {
  const token = arg(ctx, specs, "token", tString);
  specsSet(specs, ctx, "hash", createHash("sha256").update(token, "utf8").digest("hex"));
}

/** Funcs lists the functions TANGDOWN documents may call from this package. */
export const Funcs: Registry = {
  Encrypt: {
    fn: Encrypt,
    kind: FuncKind.Do,
    usage: `
in:
  plaintext: string
  key: string
out:
  ciphertext: string
`,
  },
  Decrypt: {
    fn: Decrypt,
    kind: FuncKind.Do,
    usage: `
in:
  ciphertext: string
  key: string
out:
  plaintext: string
`,
  },
  GenerateOTP: {
    fn: GenerateOTP,
    kind: FuncKind.Do,
    usage: `
in:
  issuer: string
  account-name: string
out:
  secret: string
  url: string
`,
  },
  VerifyOTP: {
    fn: VerifyOTP,
    kind: FuncKind.Rule,
    usage: `
in:
  code: string
  secret: string
`,
  },
  HashToken: {
    fn: HashToken,
    kind: FuncKind.Do,
    usage: `
in:
  token: string
out:
  hash: string
`,
  },
};
