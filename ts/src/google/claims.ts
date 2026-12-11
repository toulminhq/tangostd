import { Graph, newContext, type Context, type TraceEntry } from "toulmin";
import { goTrimSpace } from "./text.js";

/** claim returns m[key] when it is a string, else "" (m may be null). */
export function claim(m: Record<string, unknown> | null | undefined, key: string): string {
  const v = m?.[key];
  return typeof v === "string" ? v : "";
}

/**
 * claimsFact reads one string claim of the tokeninfo map that checkClaims
 * put in the claims graph context under "tokeninfo" ("" when absent).
 */
export function claimsFact(ctx: Context, key: string): string {
  const v = ctx.get("tokeninfo");
  const info = v !== null && typeof v === "object" && !Array.isArray(v) ? (v as Record<string, unknown>) : null;
  return claim(info, key);
}

const int64Min = -(1n << 63n);
const int64Max = (1n << 63n) - 1n;

/**
 * claimsExp parses the tokeninfo exp claim (Unix seconds as a string, spaces
 * trimmed) like Go's strconv.ParseInt(s, 10, 64). ok is false when it does
 * not parse (exp is then 0n).
 */
export function claimsExp(ctx: Context): [bigint, boolean] {
  const s = goTrimSpace(claimsFact(ctx, "exp"));
  if (!/^[+-]?[0-9]+$/.test(s)) return [0n, false];
  const exp = BigInt(s);
  if (exp < int64Min || exp > int64Max) return [0n, false];
  return [exp, true];
}

/**
 * identityParts returns sub (trimmed), email (trimmed, lower-cased) and the
 * byte index of the last "@" in email (-1 when none); ok is false unless sub
 * is non-blank, email has a local part and a domain, and both are at most
 * 255 bytes.
 */
export function identityParts(sub: string, email: string): [string, string, number, boolean] {
  sub = goTrimSpace(sub);
  email = goTrimSpace(email).toLowerCase();
  const i = email.lastIndexOf("@");
  const at = i < 0 ? -1 : Buffer.byteLength(email.slice(0, i), "utf8");
  const ok = sub !== "" && i > 0 && i < email.length - 1
    && Buffer.byteLength(email, "utf8") <= 255 && Buffer.byteLength(sub, "utf8") <= 255;
  return [sub, email, at, ok];
}

/**
 * googleVouches is the general rule of the claims graph: FetchTokeninfo got
 * an answer from Google, so the identity is accepted unless a counter rule
 * (audience, issuer, exp, email_verified, identity shape) rebuts it.
 */
export function googleVouches(): [number, unknown] {
  return [1, null];
}

/**
 * audienceMismatch rebuts googleVouches when the aud claim is not the client
 * ID in the context: a token minted for another app.
 */
export function audienceMismatch(ctx: Context): [number, unknown] {
  if (claimsFact(ctx, "aud") === ctx.get("client-id")) return [-1, null];
  return [1, new Error("google: audience mismatch")];
}

/** unexpectedIssuer rebuts googleVouches when iss is neither "accounts.google.com" nor "https://accounts.google.com". */
export function unexpectedIssuer(ctx: Context): [number, unknown] {
  const iss = claimsFact(ctx, "iss");
  if (iss === "accounts.google.com" || iss === "https://accounts.google.com") return [-1, null];
  return [1, new Error("google: unexpected issuer")];
}

/** invalidExp rebuts googleVouches when the exp claim is not an integer. */
export function invalidExp(ctx: Context): [number, unknown] {
  if (claimsExp(ctx)[1]) return [-1, null];
  return [1, new Error("google: invalid exp")];
}

/**
 * tokenExpired rebuts googleVouches when exp is at or before now (Unix
 * seconds in the context). An unparsable exp is invalidExp's to report.
 */
export function tokenExpired(ctx: Context): [number, unknown] {
  const [exp, ok] = claimsExp(ctx);
  if (!ok || BigInt(ctx.get("now") as number | bigint) < exp) return [-1, null];
  return [1, new Error("google: token expired")];
}

/** emailNotVerified rebuts googleVouches unless email-verified is exactly "true". */
export function emailNotVerified(ctx: Context): [number, unknown] {
  if (claimsFact(ctx, "email-verified") === "true") return [-1, null];
  return [1, new Error("google: email not verified")];
}

/** missingIdentity rebuts googleVouches when sub and email do not make an identity (identityParts). */
export function missingIdentity(ctx: Context): [number, unknown] {
  if (identityParts(claimsFact(ctx, "sub"), claimsFact(ctx, "email"))[3]) return [-1, null];
  return [1, new Error("google: missing subject or email")];
}

/**
 * newClaimsGraph declares the claims judgment: the identity Google vouched
 * for (googleVouches) is accepted unless a counter rebuts it. The counters
 * are declared in reporting order — when several hold, checkClaims reports
 * the first (firstRebuttal walks the trace in declaration order).
 */
export function newClaimsGraph(): Graph {
  const g = new Graph("google:claims");
  const vouched = g.rule(googleVouches);
  g.counter(audienceMismatch).attacks(vouched);
  g.counter(unexpectedIssuer).attacks(vouched);
  g.counter(invalidExp).attacks(vouched);
  g.counter(tokenExpired).attacks(vouched);
  g.counter(emailNotVerified).attacks(vouched);
  g.counter(missingIdentity).attacks(vouched);
  return g;
}

/**
 * claims holds the claims graph checkClaims evaluates (Go: the package
 * variable claimsGraph), in an object so a test can swap in a graph whose
 * evaluation fails.
 */
export const claims: { graph: Graph } = { graph: newClaimsGraph() };

/**
 * firstRebuttal returns the evidence error of the first activated counter in
 * trace (trace entries follow declaration order), or a generic rejection
 * when none carries an error.
 */
export function firstRebuttal(trace: TraceEntry[] | null | undefined): Error {
  for (const e of trace ?? []) {
    if (e.evidence instanceof Error && e.role === "counter" && e.activated) return e.evidence;
  }
  return new Error("google: claims rejected");
}

/**
 * checkClaims validates tokeninfo claims against clientID (empty: reject
 * everything, fail closed) with the claims graph: aud equals clientID, iss is
 * accounts.google.com with or without https://, exp (Unix seconds) is in the
 * future, email_verified is exactly "true", sub is non-blank and email has a
 * local part and a domain, both at most 255 bytes. A rejection (thrown) is
 * the first failing check in that order; a graph evaluation error is thrown
 * as is. It returns sub, the lower-cased email and display-name (name
 * trimmed, or the email's local part, cut to 100 code points).
 */
export function checkClaims(info: Record<string, unknown> | null, clientID: string): Record<string, unknown> {
  if (clientID === "") throw new Error("google: client id is not configured");
  const ctx = newContext();
  ctx.set("tokeninfo", info);
  ctx.set("client-id", clientID);
  ctx.set("now", Math.floor(Date.now() / 1000));
  const results = claims.graph.evaluate(ctx, { trace: true });
  if (results.length === 0 || results[0].verdict <= 0) throw firstRebuttal(results[0]?.trace);
  const [sub, email] = identityParts(claim(info, "sub"), claim(info, "email"));
  let name = goTrimSpace(claim(info, "name"));
  if (name === "") name = email.slice(0, email.lastIndexOf("@"));
  const runes = [...name];
  if (runes.length > 100) name = runes.slice(0, 100).join("");
  return { sub, email, "display-name": name };
}
