import { maxTokenLen } from "./consts.js";

/**
 * isBase64URLPart reports whether part is non-empty and only base64url
 * characters, so it needs no URL encoding in the tokeninfo query.
 */
export function isBase64URLPart(part: string): boolean {
  return /^[A-Za-z0-9_-]+$/.test(part);
}

/**
 * isJWTShape reports whether token is 1..4096 bytes of three dot-separated
 * base64url parts. Anything else is rejected before calling Google.
 */
export function isJWTShape(token: string): boolean {
  const n = Buffer.byteLength(token, "utf8");
  if (n === 0 || n > maxTokenLen) return false;
  const parts = token.split(".");
  if (parts.length !== 3) return false;
  return parts.every(isBase64URLPart);
}
