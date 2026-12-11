import { createHash, randomBytes } from "node:crypto";
import { arg, FuncKind, optArg, specsGet, specsSet, type Context, type Registry, type Specs } from "toulmin";
import { tString } from "../internal/check.js";
import { plainNumbers } from "./claims.js";
import { currentConfig } from "./config.js";
import { parseToken, refreshTokenHash, refreshTyp, signToken } from "./jwt.js";
import { compareHashAndPassword, DummyHash, ErrNoPasswordHash, generateFromPassword } from "./password.js";

export { configure, type Config } from "./config.js";
export { DummyHash, ErrNoPasswordHash } from "./password.js";

/**
 * HashPassword hashes the input password with bcrypt (cost 10, Go's
 * bcrypt.DefaultCost) and writes it to hashed-password. A password over 72
 * bytes throws, as does a missing input or an output error.
 */
export function HashPassword(ctx: Context, specs: Specs): void {
  const password = arg(ctx, specs, "password", tString);
  specsSet(specs, ctx, "hashed-password", generateFromPassword(password));
}

/**
 * VerifyPassword is a rule: +1 when password matches password-hash, -1
 * otherwise. password-hash is optional: when it is missing or empty the
 * password is still compared against DummyHash so both paths pay the same
 * bcrypt cost, and the result is -1 with ErrNoPasswordHash as evidence.
 * Other -1 evidence is the bcrypt error or the input error. Callers map -1
 * to 401.
 */
export function VerifyPassword(ctx: Context, specs: Specs): [number, unknown] {
  let hash: string;
  let password: string;
  try {
    hash = optArg(ctx, specs, "password-hash", tString) ?? "";
    password = arg(ctx, specs, "password", tString);
  } catch (e) {
    return [-1, e];
  }
  if (hash === "") {
    compareHashAndPassword(DummyHash, password);
    return [-1, ErrNoPasswordHash];
  }
  const err = compareHashAndPassword(hash, password);
  if (err !== null) return [-1, err];
  return [1, null];
}

/**
 * NewOpaqueToken writes an opaque one-time token — 32 random bytes as 64
 * hex characters — to token, and its SHA-256 hex to hash. Either output may
 * be left undeclared; an invalid output throws.
 */
export function NewOpaqueToken(ctx: Context, specs: Specs): void {
  const token = randomBytes(32).toString("hex");
  specsSet(specs, ctx, "token", token);
  specsSet(specs, ctx, "hash", createHash("sha256").update(token, "utf8").digest("hex"));
}

/** GenerateResetToken is NewOpaqueToken under the ssac name (token and hash). */
export function GenerateResetToken(ctx: Context, specs: Specs): void {
  NewOpaqueToken(ctx, specs);
}

/**
 * IssueToken signs a new HS256 access token carrying the optional input
 * claims (a plain object; null or absent means none) plus `exp` = now +
 * accessTTL and a random `jti`, and writes access-token and expires-at
 * (Date, equal to `exp`). The secret is read from process.env on every call.
 * An unset secretEnv, an empty or short secret, accessTTL <= 0, or claims
 * that are not a JSON object throw.
 */
export async function IssueToken(ctx: Context, specs: Specs): Promise<void> {
  const [claims] = specsGet(specs, ctx, "claims");
  const cfg = currentConfig();
  const [token, exp] = await signToken(cfg, cfg.accessTTL, "AccessTTL", claims);
  specsSet(specs, ctx, "access-token", token);
  specsSet(specs, ctx, "expires-at", exp);
}

/**
 * RefreshToken is IssueToken with refreshTTL; the token also carries `typ`
 * = "refresh". It writes refresh-token, expires-at and hash (the token's
 * sha256 hex). It stores nothing: the issuing op saves hash through its
 * model.
 */
export async function RefreshToken(ctx: Context, specs: Specs): Promise<void> {
  const [claims] = specsGet(specs, ctx, "claims");
  const cfg = currentConfig();
  const [token, exp] = await signToken(cfg, cfg.refreshTTL, "RefreshTTL", claims);
  specsSet(specs, ctx, "refresh-token", token);
  specsSet(specs, ctx, "expires-at", exp);
  specsSet(specs, ctx, "hash", refreshTokenHash(token));
}

/**
 * HashRefreshToken writes the sha256 hex digest of the input token to hash —
 * the same value RefreshToken and RefreshRotate emit. It touches no storage.
 */
export function HashRefreshToken(ctx: Context, specs: Specs): void {
  const token = arg(ctx, specs, "token", tString);
  specsSet(specs, ctx, "hash", refreshTokenHash(token));
}

/**
 * VerifyToken verifies the input token as an HS256-signed, unexpired JWT and
 * writes its claim set to claims. Integers that fit int64 come out as number
 * when safe and bigint otherwise (IDs beyond 2^53 stay exact); other numbers
 * as number. Any other alg, a bad signature, an expired token, a token
 * without `exp`, a refresh token (`typ` = "refresh") or a missing secret
 * throws (callers map it to 401).
 */
export async function VerifyToken(ctx: Context, specs: Specs): Promise<void> {
  const token = arg(ctx, specs, "token", tString);
  const claims = await parseToken(token);
  if (claims["typ"] === refreshTyp) throw new Error("auth: refresh token used as access token");
  specsSet(specs, ctx, "claims", plainNumbers(claims));
}

/**
 * RefreshRotate touches no storage. It verifies the input refresh-token
 * (HS256 signature, expiry, typ = "refresh"), then signs a new access token
 * (accessTTL) and refresh token (refreshTTL) carrying the same claims, minus
 * the old exp, jti and typ. It writes claims (numbers as in VerifyToken),
 * old-hash (sha256 hex of the input token), access-token, refresh-token,
 * refresh-hash (sha256 hex of the new refresh token) and expires-at (the new
 * refresh token's expiry). Revocation is the calling op's job through its
 * model. Every failure throws (callers map it to 401).
 */
export async function RefreshRotate(ctx: Context, specs: Specs): Promise<void> {
  const refreshToken = arg(ctx, specs, "refresh-token", tString);
  let claims;
  try {
    claims = await parseToken(refreshToken);
  } catch (e) {
    throw new Error(`auth: verify refresh token: ${(e as Error).message}`, { cause: e });
  }
  if (claims["typ"] !== refreshTyp) throw new Error("auth: access token used as refresh token");
  delete claims["exp"];
  delete claims["jti"];
  delete claims["typ"];

  const cfg = currentConfig();
  let access: string;
  try {
    [access] = await signToken(cfg, cfg.accessTTL, "AccessTTL", claims);
  } catch (e) {
    throw new Error(`auth: issue access token: ${(e as Error).message}`, { cause: e });
  }
  let refresh: string;
  let exp: Date;
  try {
    [refresh, exp] = await signToken(cfg, cfg.refreshTTL, "RefreshTTL", claims);
  } catch (e) {
    throw new Error(`auth: issue refresh token: ${(e as Error).message}`, { cause: e });
  }

  specsSet(specs, ctx, "claims", plainNumbers(claims));
  specsSet(specs, ctx, "old-hash", refreshTokenHash(refreshToken));
  specsSet(specs, ctx, "access-token", access);
  specsSet(specs, ctx, "refresh-token", refresh);
  specsSet(specs, ctx, "refresh-hash", refreshTokenHash(refresh));
  specsSet(specs, ctx, "expires-at", exp);
}

/** Funcs lists the functions TANGO documents may call from this package. */
export const Funcs: Registry = {
  HashPassword: { fn: HashPassword, kind: FuncKind.Do, usage: `
in:
  password: string
out:
  hashed-password: string
` },
  VerifyPassword: { fn: VerifyPassword, kind: FuncKind.Rule, usage: `
in:
  password-hash: string
  password: string
` },
  GenerateResetToken: { fn: GenerateResetToken, kind: FuncKind.Do, usage: `
out:
  token: string
  hash: string
` },
  NewOpaqueToken: { fn: NewOpaqueToken, kind: FuncKind.Do, usage: `
out:
  token: string
  hash: string
` },
  IssueToken: { fn: IssueToken, kind: FuncKind.Do, usage: `
in:
  claims: any
out:
  access-token: string
  expires-at: time.Time
` },
  RefreshToken: { fn: RefreshToken, kind: FuncKind.Do, usage: `
in:
  claims: any
out:
  refresh-token: string
  expires-at: time.Time
  hash: string
` },
  HashRefreshToken: { fn: HashRefreshToken, kind: FuncKind.Do, usage: `
in:
  token: string
out:
  hash: string
` },
  VerifyToken: { fn: VerifyToken, kind: FuncKind.Do, usage: `
in:
  token: string
out:
  claims: map[string]any
` },
  RefreshRotate: { fn: RefreshRotate, kind: FuncKind.Do, usage: `
in:
  refresh-token: string
out:
  claims: map[string]any
  old-hash: string
  access-token: string
  refresh-token: string
  refresh-hash: string
  expires-at: time.Time
` },
};
