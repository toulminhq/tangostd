import { arg, InSpec, optArg, specsGet, type Context, type Specs } from "toulmin";
import { tInt64, tMap, tString } from "../internal/check.js";
import { addCookie, canonicalHeaderKey, isRedirectStatus, optStrings, readCookie, readFileData, setKind } from "./helpers.js";
import { CtxKey, from, KindFile, KindJSON, KindNoContent, KindRedirect, Value } from "./value.js";

/**
 * JSON is the TANGO success-response do:
 *
 *	{user: 맥락["user"]} 로 `response`.`JSON` 한다
 *
 * The whole argument object is the response body: each input name is a body
 * field and its value (a ctx reference resolved now, or a literal) the field
 * value. A ctx reference that is absent becomes null (JSON null). It sets the
 * response to kind KindJSON, status 0 (the host answers with the operation's
 * OpenAPI success status) and that body, keeping added headers and cookies.
 * It does not stop the workflow. Outputs are ignored.
 */
export function JSON(ctx: Context, specs: Specs): void {
  const body: Record<string, unknown> = {};
  for (const sp of specs ?? []) {
    if (!(sp instanceof InSpec)) continue;
    const [v, ok] = specsGet(specs, ctx, sp.name);
    body[sp.name] = ok ? v : null;
  }
  setKind(ctx, { kind: KindJSON, body });
}

/**
 * JSONStatus is JSON with an explicit status, for an operation with more than
 * one success response:
 *
 *	{status: 202, body: {job: 맥락["job"]}} 로 `response`.`JSONStatus` 한다
 *
 * Inputs: status (int64, 100–599, required) and body (map[string]any,
 * optional — missing or null is the empty object). Throws on a bad input.
 */
export function JSONStatus(ctx: Context, specs: Specs): void {
  const status = arg(ctx, specs, "status", tInt64);
  if (status < 100 || status > 599) throw new Error(`response: JSONStatus: status ${status} is not an HTTP status`);
  const body = optArg(ctx, specs, "body", tMap) ?? {};
  setKind(ctx, { kind: KindJSON, status, body });
}

/**
 * NoContent answers 204 No Content (kind KindNoContent), keeping added
 * headers and cookies. It takes no inputs.
 */
export function NoContent(ctx: Context, _specs: Specs): void {
  setKind(ctx, { kind: KindNoContent, status: 204 });
}

/**
 * Redirect answers a redirect to location (string, required, non-empty) with
 * status (int64, optional: 301, 302, 303, 307 or 308; default 302):
 *
 *	{location: 맥락["url"], status: 303} 로 `response`.`Redirect` 한다
 */
export function Redirect(ctx: Context, specs: Specs): void {
  const location = arg(ctx, specs, "location", tString);
  if (location === "") throw new Error("response: Redirect: location is empty");
  const status = optArg(ctx, specs, "status", tInt64) || 302;
  if (!isRedirectStatus(status)) {
    throw new Error(`response: Redirect: status ${status} is not 301, 302, 303, 307 or 308`);
  }
  setKind(ctx, { kind: KindRedirect, status, location });
}

/**
 * File answers a file (kind KindFile, status 0 = OpenAPI success status):
 *
 *	{content: 맥락["data"], filename: 맥락["doc"]["name"]} 로 `response`.`File` 한다
 *
 * Inputs (all string, optional): path (a local file the host serves) or
 * content (the bytes, e.g. file.Download's body) — exactly one; filename
 * (default: base of path), content-type (default: by filename extension,
 * else application/octet-stream), disposition ("attachment" default or
 * "inline"). See FileData.
 */
export function File(ctx: Context, specs: Specs): void {
  setKind(ctx, { kind: KindFile, file: readFileData(ctx, specs) });
}

/**
 * Cookie adds a Set-Cookie to the response, kept whatever response-kind do
 * runs before or after:
 *
 *	{name: "sid", value: 맥락["sess"]["token"], max-age: 86400} 로 `response`.`Cookie` 한다
 *
 * Inputs: name (string, required), value (string), max-age (int64 seconds;
 * 0 or missing = session cookie, negative = delete — see ClearCookie), path
 * (default "/"), domain (default host-only), secure and http-only (bool,
 * default true), same-site ("lax" default, "strict", "none"; none needs
 * secure).
 */
export function Cookie(ctx: Context, specs: Specs): void {
  addCookie(ctx, readCookie(ctx, specs));
}

/**
 * ClearCookie adds a Set-Cookie that deletes the cookie name (maxAge -1,
 * rendered as Max-Age=0). The browser matches name, path and domain, so give
 * the path (default "/") and domain the cookie was set with. Secure, HttpOnly
 * and SameSite=Lax as Cookie's defaults.
 *
 *	{name: "sid"} 로 `response`.`ClearCookie` 한다
 */
export function ClearCookie(ctx: Context, specs: Specs): void {
  const name = arg(ctx, specs, "name", tString);
  if (name === "") throw new Error("response: ClearCookie: name is empty");
  const s = optStrings(ctx, specs, "path", "domain");
  addCookie(ctx, {
    name, value: "", path: s["path"] || "/", domain: s["domain"], maxAge: -1, secure: true, httpOnly: true, sameSite: "Lax",
  });
}

/**
 * Header adds one response header (name and value, both string, required;
 * name non-empty). Values accumulate under the canonical name (Go:
 * http.Header.Add) and survive any response-kind do called before or after.
 */
export function Header(ctx: Context, specs: Specs): void {
  const name = arg(ctx, specs, "name", tString);
  if (name === "") throw new Error("response: Header: name is empty");
  const value = arg(ctx, specs, "value", tString);
  const [cur] = from(ctx);
  const h: Record<string, string[]> = {};
  for (const [k, vs] of Object.entries(cur.headers ?? {})) h[k] = [...vs];
  const key = canonicalHeaderKey(name);
  (h[key] ??= []).push(value);
  ctx.set(CtxKey, new Value({ ...cur, headers: h }));
}
