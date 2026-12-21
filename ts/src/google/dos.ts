import { arg, optArg, specsSet, type Context, type Specs } from "tangine";
import { wrap } from "../errors/index.js";
import { tMap, tString } from "../internal/check.js";
import { checkClaims } from "./claims.js";
import { requestTimeout } from "./consts.js";
import { isJWTShape } from "./shape.js";
import { goTrimSpace } from "./text.js";
import { baseURL, getTokeninfo } from "./tokeninfo.js";

/**
 * FetchTokeninfo is a do. Inputs: id-token (from Google Identity Services)
 * and the optional base-url-env, the NAME of an environment variable that
 * replaces https://oauth2.googleapis.com (for a local mock; https, or http
 * on a loopback host only). A token that is not JWT-shaped is rejected
 * without a request. It writes tokeninfo, a map with the string claims iss,
 * aud, sub, email, email-verified, exp and name, unchecked: ValidateClaims
 * checks them. A malformed token or a failed lookup is a 401 ServiceError; a
 * missing or mistyped input is a plain Error. The request uses the init
 * fetch and a 5-second timeout.
 */
export async function FetchTokeninfo(ctx: Context, specs: Specs): Promise<void> {
  const token = arg(ctx, specs, "id-token", tString);
  const envName = optArg(ctx, specs, "base-url-env", tString) ?? "";
  if (!isJWTShape(token)) {
    throw wrap(401, "", "", new Error("google id token: malformed"));
  }
  let info;
  try {
    info = await getTokeninfo(baseURL(envName), token, AbortSignal.timeout(requestTimeout));
  } catch (e) {
    throw wrap(401, "", "", e);
  }
  specsSet(specs, ctx, "tokeninfo", {
    "iss": info.iss,
    "aud": info.aud,
    "sub": info.sub,
    "email": info.email,
    "email-verified": info.emailVerified,
    "exp": info.exp,
    "name": info.name,
  });
}

/**
 * ValidateClaims is a do. Inputs: tokeninfo (FetchTokeninfo's map) and
 * client-id-env, the NAME of the environment variable holding the OAuth
 * client ID (read on every call; unset rejects every token). It writes
 * google, a map with sub (the account identifier — not the email), email
 * (lower-cased) and display-name. A claim that fails the checks of
 * checkClaims is a 401 ServiceError; a missing or mistyped input is a plain
 * Error. It reads only the environment and the clock.
 */
export function ValidateClaims(ctx: Context, specs: Specs): void {
  const info = arg(ctx, specs, "tokeninfo", tMap);
  const envName = arg(ctx, specs, "client-id-env", tString);
  let identity;
  try {
    identity = checkClaims(info, goTrimSpace(process.env[envName] ?? ""));
  } catch (e) {
    throw wrap(401, "", "", e);
  }
  specsSet(specs, ctx, "google", identity);
}
