// Strict hex/base64 decoders and AES-GCM helpers shared by crypto and mfa.
// Internal: not exported from the package entry points.
//
// Node's Buffer.from is lenient (it stops at the first bad character); Go's
// hex.DecodeString and base64.StdEncoding.DecodeString reject bad input.
// These decoders throw where Go returns an error.
import { createCipheriv, createDecipheriv } from "node:crypto";

/** decodeHexStrict mirrors Go hex.DecodeString: even length, hex digits only. */
export function decodeHexStrict(s: string): Buffer {
  if (s.length % 2 !== 0) throw new Error("encoding/hex: odd length hex string");
  if (!/^[0-9a-fA-F]*$/.test(s)) throw new Error("encoding/hex: invalid byte");
  return Buffer.from(s, "hex");
}

/**
 * decodeBase64Strict mirrors Go base64.StdEncoding.DecodeString: standard
 * alphabet, padded to a multiple of 4. Like Go, "\r" and "\n" are ignored.
 */
export function decodeBase64Strict(s: string): Buffer {
  const t = s.replace(/[\r\n]/g, "");
  if (t.length % 4 !== 0 || !/^[A-Za-z0-9+/]*={0,2}$/.test(t)) {
    throw new Error("illegal base64 data");
  }
  return Buffer.from(t, "base64");
}

export const gcmNonceSize = 12;
const gcmTagSize = 16;

function gcmAlgorithm(key: Uint8Array): "aes-128-gcm" | "aes-192-gcm" | "aes-256-gcm" {
  switch (key.length) {
    case 16:
      return "aes-128-gcm";
    case 24:
      return "aes-192-gcm";
    case 32:
      return "aes-256-gcm";
    default:
      throw new Error(`crypto/aes: invalid key size ${key.length}`);
  }
}

/** checkAESKey throws like Go aes.NewCipher for a key that is not 16, 24 or 32 bytes. */
export function checkAESKey(key: Uint8Array): void {
  gcmAlgorithm(key);
}

/** gcmSeal returns nonce || ciphertext || tag (Go: gcm.Seal(nonce, nonce, plaintext, aad)). */
export function gcmSeal(key: Uint8Array, nonce: Uint8Array, plaintext: Uint8Array, aad?: Uint8Array): Buffer {
  const c = createCipheriv(gcmAlgorithm(key), key, nonce, { authTagLength: gcmTagSize });
  if (aad) c.setAAD(aad);
  const body = Buffer.concat([c.update(plaintext), c.final()]);
  return Buffer.concat([Buffer.from(nonce), body, c.getAuthTag()]);
}

/**
 * gcmOpen opens ciphertext || tag under nonce (Go: gcm.Open). It throws
 * "cipher: message authentication failed" on tampering or a wrong key.
 */
export function gcmOpen(key: Uint8Array, nonce: Uint8Array, sealed: Uint8Array, aad?: Uint8Array): Buffer {
  const alg = gcmAlgorithm(key);
  if (sealed.length < gcmTagSize) throw new Error("cipher: message authentication failed");
  const body = sealed.subarray(0, sealed.length - gcmTagSize);
  const tag = sealed.subarray(sealed.length - gcmTagSize);
  try {
    const d = createDecipheriv(alg, key, nonce, { authTagLength: gcmTagSize });
    if (aad) d.setAAD(aad);
    d.setAuthTag(tag);
    return Buffer.concat([d.update(body), d.final()]);
  } catch {
    throw new Error("cipher: message authentication failed");
  }
}
