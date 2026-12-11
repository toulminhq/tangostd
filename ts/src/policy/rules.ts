import { arg, findSpec, optArg, specsGet, type Context, type Specs } from "toulmin";
import { tString, tStringArray } from "../internal/check.js";
import { isNilValue, sameIP, scalarArg, tRateLimiter, tStringMap } from "./helpers.js";
import { HeaderSpec, IPListSpec, RoleSpec } from "./specs.js";

/**
 * HasHeader is a rule: +1 when the input headers has a non-empty value for
 * the header name, -1 otherwise. The name comes from a HeaderSpec anywhere in
 * specs; without one it is the input header. headers is optional (missing is
 * -1); a missing header name or a mistyped input is -1 with the error as
 * evidence.
 */
export function HasHeader(ctx: Context, specs: Specs): [number, unknown] {
  let name: string;
  let headers: Record<string, string> | null;
  try {
    const hs = findSpec(specs, "HeaderSpec");
    name = hs instanceof HeaderSpec ? hs.header : arg(ctx, specs, "header", tString);
    headers = optArg(ctx, specs, "headers", tStringMap);
  } catch (e) {
    return [-1, e];
  }
  if (headers === null || !Object.hasOwn(headers, name) || headers[name] === "") return [-1, null];
  return [1, null];
}

/** IsAuthenticated is a rule: +1 when the input user is present and not null, -1 otherwise. */
export function IsAuthenticated(ctx: Context, specs: Specs): [number, unknown] {
  const [user] = specsGet(specs, ctx, "user");
  if (isNilValue(user)) return [-1, null];
  return [1, null];
}

/**
 * IsInRole is a rule: +1 when there is a user and its user-role equals the
 * required role (compared as scalar text, so 2 equals "2"), -1 otherwise. The
 * role comes from a RoleSpec anywhere in specs; without one it is the input
 * role. An empty user-role never matches. A missing or non-scalar input is -1
 * with the error as evidence.
 */
export function IsInRole(ctx: Context, specs: Specs): [number, unknown] {
  const [user] = specsGet(specs, ctx, "user");
  if (isNilValue(user)) return [-1, null];
  let userRole: string;
  let want: string;
  try {
    userRole = scalarArg(ctx, specs, "user-role");
    const rs = findSpec(specs, "RoleSpec");
    want = rs instanceof RoleSpec ? rs.role : scalarArg(ctx, specs, "role");
  } catch (e) {
    return [-1, e];
  }
  if (userRole === "" || userRole !== want) return [-1, null];
  return [1, null];
}

/**
 * IsIPInList is a rule: +1 when the input client-ip is in the list, -1
 * otherwise. The list comes from an IPListSpec anywhere in specs; without one
 * it is the input list. Addresses compare as IPs (an IPv4-mapped IPv6 equals
 * its IPv4); a missing or mistyped input is -1 with the error as evidence.
 */
export function IsIPInList(ctx: Context, specs: Specs): [number, unknown] {
  let list: string[];
  let clientIP: string;
  try {
    const ls = findSpec(specs, "IPListSpec");
    list = ls instanceof IPListSpec ? ls.list : arg(ctx, specs, "list", tStringArray);
    clientIP = arg(ctx, specs, "client-ip", tString);
  } catch (e) {
    return [-1, e];
  }
  for (const ip of list) {
    if (sameIP(ip, clientIP)) return [1, null];
  }
  return [-1, null];
}

/**
 * IsOwner is a rule: +1 when there is a user and its user-id equals the
 * resource-owner (compared as scalar text), -1 otherwise. An empty id never
 * matches. A missing or non-scalar input is -1 with the error as evidence.
 */
export function IsOwner(ctx: Context, specs: Specs): [number, unknown] {
  const [user] = specsGet(specs, ctx, "user");
  if (isNilValue(user)) return [-1, null];
  let userID: string;
  let owner: string;
  try {
    userID = scalarArg(ctx, specs, "user-id");
    owner = scalarArg(ctx, specs, "resource-owner");
  } catch (e) {
    return [-1, e];
  }
  if (userID === "" || userID !== owner) return [-1, null];
  return [1, null];
}

/**
 * IsRateLimited is a rule: +1 when the input rate-limiter reports the input
 * client-ip as limited, -1 otherwise. rate-limiter is optional (missing is -1
 * with null evidence); a mistyped input or missing client-ip is -1 with the
 * error as evidence.
 */
export function IsRateLimited(ctx: Context, specs: Specs): [number, unknown] {
  let clientIP: string;
  try {
    const limiter = optArg(ctx, specs, "rate-limiter", tRateLimiter);
    if (limiter === null) return [-1, null];
    clientIP = arg(ctx, specs, "client-ip", tString);
    if (!limiter.isLimited(clientIP)) return [-1, null];
  } catch (e) {
    return [-1, e];
  }
  return [1, null];
}
