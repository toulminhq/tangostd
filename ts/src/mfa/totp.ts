// mfa helpers: key derivation, secret encryption, TOTP codes and backup-code
// hashes. Not re-exported from the package entry point.
import { createHmac, timingSafeEqual } from "node:crypto";
import { arg, type Context, type Specs } from "tangine";
import { tString } from "../internal/check.js";
import { decodeBase64Strict, decodeHexStrict, gcmOpen, gcmSeal } from "../internal/crypto-codec.js";
import { deps } from "./deps.js";

/** TOTP parameters (RFC 6238: SHA-1, 6 digits, 30-second steps), the stored secret prefix and the backup code count. */
export const totpDigits = 6;
export const totpPeriod = 30;
export const encPrefix = "v1:";
export const backupCodeCount = 10;

/**
 * keyInputs reads the inputs every mfa function shares: key-env, the NAME of
 * the environment variable holding the 64-hex master key, and domain, the
 * label that separates this application's derived keys and AAD from others.
 */
export function keyInputs(ctx: Context, specs: Specs): { keyEnv: string; domain: string } {
  const keyEnv = arg(ctx, specs, "key-env", tString);
  const domain = arg(ctx, specs, "domain", tString);
  return { keyEnv, domain };
}

/**
 * masterKey reads process.env[keyEnv] on every call and decodes it as 64 hex
 * characters. A missing or malformed key throws, so callers fail closed.
 */
export function masterKey(keyEnv: string): Buffer {
  let k: Buffer | null = null;
  try {
    k = decodeHexStrict((process.env[keyEnv] ?? "").trim());
  } catch {
    k = null;
  }
  if (k === null || k.length !== 32) throw new Error(`mfa: ${keyEnv} must be 64 hex characters (32 bytes)`);
  return k;
}

/**
 * subKey derives a per-purpose key: HMAC-SHA256(master, domain + " mfa " +
 * purpose). Purposes are "totp-secret v1" and "backup-code v1".
 */
export function subKey(keyEnv: string, domain: string, purpose: string): Buffer {
  const k = masterKey(keyEnv);
  return createHmac("sha256", k).update(domain + " mfa " + purpose, "utf8").digest();
}

/** secretAAD binds an encrypted secret to its user: a ciphertext moved to another user's row does not decrypt. */
export function secretAAD(domain: string, userID: number): Buffer {
  return Buffer.from(domain + "-totp-secret:" + String(userID), "utf8");
}

export interface GCM {
  nonceSize: number;
  overhead: number;
  seal(nonce: Uint8Array, plaintext: Uint8Array, aad: Uint8Array): Buffer;
  open(nonce: Uint8Array, sealed: Uint8Array, aad: Uint8Array): Buffer;
}

/** newGCM builds AES-256-GCM over the "totp-secret v1" sub-key. */
export function newGCM(keyEnv: string, domain: string): GCM {
  const k = subKey(keyEnv, domain, "totp-secret v1");
  return {
    nonceSize: 12,
    overhead: 16,
    seal: (nonce, plaintext, aad) => gcmSeal(k, nonce, plaintext, aad),
    open: (nonce, sealed, aad) => gcmOpen(k, nonce, sealed, aad),
  };
}

/** encryptSecret seals raw with a fresh random nonce and the user's AAD and returns "v1:" + base64(nonce || ciphertext+tag). */
export function encryptSecret(keyEnv: string, domain: string, userID: number, raw: Uint8Array): string {
  const gcm = newGCM(keyEnv, domain);
  const nonce = deps.randomBytes(gcm.nonceSize);
  return encPrefix + gcm.seal(nonce, raw, secretAAD(domain, userID)).toString("base64");
}

/**
 * decryptSecret opens a "v1:" ciphertext for userID. An unknown prefix, bad
 * base64, a missing or wrong key, a ciphertext shorter than the nonce, or a
 * ciphertext bound to another user throws.
 */
export function decryptSecret(keyEnv: string, domain: string, userID: number, enc: string): Buffer {
  if (!enc.startsWith(encPrefix)) throw new Error("mfa: unknown totp secret format");
  const data = decodeBase64Strict(enc.slice(encPrefix.length));
  const gcm = newGCM(keyEnv, domain);
  if (data.length < gcm.nonceSize) throw new Error("mfa: totp secret too short");
  return gcm.open(data.subarray(0, gcm.nonceSize), data.subarray(gcm.nonceSize), secretAAD(domain, userID));
}

/** totpCode is HOTP(key, step) truncated to totpDigits decimal digits. */
export function totpCode(key: Uint8Array, step: number): string {
  const msg = Buffer.alloc(8);
  msg.writeBigUInt64BE(BigInt.asUintN(64, BigInt(step)));
  const sum = createHmac("sha1", key).update(msg).digest();
  const off = sum[sum.length - 1] & 0x0f;
  const bin = sum.readUInt32BE(off) & 0x7fffffff;
  return String(bin % 1_000_000).padStart(totpDigits, "0");
}

function constantTimeEqual(a: string, b: string): boolean {
  const x = Buffer.from(a, "utf8");
  const y = Buffer.from(b, "utf8");
  return x.length === y.length && timingSafeEqual(x, y);
}

/**
 * matchStep checks steps cur-1..cur+1, skipping any step at or below lastUsed
 * (replay), and compares in constant time. It returns the last matching step,
 * or -1 when none matches.
 */
export function matchStep(key: Uint8Array, code: string, cur: number, lastUsed: number): number {
  let matched = -1;
  for (let step = cur - 1; step <= cur + 1; step++) {
    if (step <= lastUsed) continue;
    if (constantTimeEqual(totpCode(key, step), code)) matched = step;
  }
  return matched;
}

/** backupHash binds a normalized backup code to its user. */
export function backupHash(key: Uint8Array, userID: number, normalized: string): string {
  return createHmac("sha256", key).update(String(userID) + ":" + normalized, "utf8").digest("hex");
}

/** normalizeBackupCode trims, removes "-", " " and "\t", and lower-cases. */
export function normalizeBackupCode(code: string): string {
  return code.trim().replace(/[- \t]/g, "").toLowerCase();
}
