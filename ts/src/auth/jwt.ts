// HS256 JWT signing and parsing shared by IssueToken, RefreshToken,
// VerifyToken and RefreshRotate (Go: signToken, parseToken, refreshTyp,
// refreshTokenHash). Internal: not re-exported from the package entry point.
import { createHash, randomBytes } from "node:crypto";
import { CompactSign, compactVerify } from "jose";
import { claimsToMap, decodeJSONNumber, JsonNumber, marshalJSON, type Claims } from "./claims.js";
import { currentConfig, jwtSecret, type ResolvedConfig } from "./config.js";
import { isPlainObject } from "../internal/check.js";

/**
 * refreshTyp is the `typ` claim of every refresh token. Access and refresh
 * tokens share the signing secret, so without it a refresh token would pass
 * VerifyToken as an access token. RefreshRotate requires it.
 */
export const refreshTyp = "refresh";

const utf8 = new TextEncoder();

/** refreshTokenHash returns the sha256 hex digest (64 lowercase hex characters) of token. */
export function refreshTokenHash(token: string): string {
  return createHash("sha256").update(token, "utf8").digest("hex");
}

/**
 * signToken signs claims as an HS256 JWT whose `exp` is now + ttl (seconds,
 * floored) and whose `jti` is 16 random bytes in hex. ttl is in
 * milliseconds; ttlName names the Config field in the "not configured" error.
 * The secret is checked before the TTL, the TTL before the claims. A refresh
 * token (ttlName "RefreshTTL") also carries `typ` = refreshTyp. Resolves to
 * [token, expiry].
 */
export async function signToken(cfg: ResolvedConfig, ttl: number, ttlName: string, claims: unknown): Promise<[string, Date]> {
  const secret = jwtSecret(cfg);
  if (!(ttl > 0)) throw new Error(`auth: ${ttlName} not configured`);
  let m: Claims;
  try {
    m = claimsToMap(claims);
  } catch (e) {
    throw new Error(`auth: marshal claims: ${(e as Error).message}`, { cause: e });
  }
  const exp = new Date(Date.now() + ttl);
  m["exp"] = Math.floor(exp.getTime() / 1000);
  m["jti"] = randomBytes(16).toString("hex");
  if (ttlName === "RefreshTTL") m["typ"] = refreshTyp;
  const signed = await new CompactSign(utf8.encode(marshalJSON(m)))
    .setProtectedHeader({ alg: "HS256", typ: "JWT" })
    .sign(utf8.encode(secret));
  return [signed, exp];
}

/** numericDateMs reads a NumericDate claim as whole seconds in ms; null when absent. */
function numericDateMs(claims: Claims, name: string): number | null {
  const v = claims[name];
  if (v === undefined || v === null) return null;
  const f = v instanceof JsonNumber ? Number(v.raw) : typeof v === "number" ? v : NaN;
  if (!Number.isFinite(f)) throw new Error(`token has invalid claims: ${name} is invalid`);
  return Math.trunc(f) * 1000;
}

/**
 * parseToken verifies token as an HS256-signed JWT and returns its claim
 * set, numbers kept as JsonNumber. Only HS256 is accepted (alg confusion,
 * alg=none are refused). A token without `exp`, an expired one (now >= exp)
 * or one not yet valid (now < nbf) is refused. A missing secret throws.
 */
export async function parseToken(token: string): Promise<Claims> {
  const secret = jwtSecret(currentConfig());
  const { payload } = await compactVerify(token, utf8.encode(secret), { algorithms: ["HS256"] });
  let claims: unknown;
  try {
    claims = decodeJSONNumber(new TextDecoder().decode(payload));
  } catch (e) {
    throw new Error("token is malformed: could not JSON decode claim", { cause: e });
  }
  if (!isPlainObject(claims)) throw new Error("token is malformed: could not JSON decode claim");
  const now = Date.now();
  const exp = numericDateMs(claims, "exp");
  if (exp === null) throw new Error("token has invalid claims: token is missing required claim: exp claim is required");
  if (!(now < exp)) throw new Error("token has invalid claims: token is expired");
  const nbf = numericDateMs(claims, "nbf");
  if (nbf !== null && now < nbf) throw new Error("token has invalid claims: token is not valid yet");
  return claims;
}
