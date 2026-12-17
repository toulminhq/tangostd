// Package-internal helpers of response (not re-exported from index.ts).
import { arg, optArg, specsGet, type Context, type Specs } from "toulmin";
import { tBool, tInt64, tString } from "../internal/check.js";
import { CtxKey, from, Value, type FileData, type Kind, type ResponseCookie, type SameSite } from "./value.js";

const q = (s: string) => JSON.stringify(s);

/**
 * addCookie appends c to the current Value's cookies (copied, so an earlier
 * Value read with from is not changed) and stores the Value.
 */
export function addCookie(ctx: Context, c: ResponseCookie): void {
  const [cur] = from(ctx);
  ctx.set(CtxKey, new Value({ ...cur, cookies: [...(cur.cookies ?? []), c] }));
}

/**
 * setKind stores next as the response, carrying over the current headers and
 * cookies (Header/Cookie dos may run before or after the kind do).
 */
export function setKind(ctx: Context, next: Partial<Value> & { kind: Kind }): void {
  const [cur] = from(ctx);
  ctx.set(CtxKey, new Value({ ...next, headers: cur.headers, cookies: cur.cookies }));
}

/**
 * optBool reads the bool input name; a missing input (or absent ctx path)
 * gives def, a null value false, another type an error.
 */
export function optBool(ctx: Context, specs: Specs, name: string, def: boolean): boolean {
  const [, ok] = specsGet(specs, ctx, name);
  if (!ok) return def;
  return optArg(ctx, specs, name, tBool) ?? false;
}

/**
 * optStrings reads each named optional string input (missing or null is "");
 * the first input of another type is an error.
 */
export function optStrings(ctx: Context, specs: Specs, ...names: string[]): Record<string, string> {
  const out: Record<string, string> = {};
  for (const name of names) out[name] = optArg(ctx, specs, name, tString) ?? "";
  return out;
}

/** parseSameSite maps a same-site input ("lax", "strict", "none", any case) to SameSite; empty is Lax. */
export function parseSameSite(s: string): SameSite {
  switch (s.toLowerCase()) {
    case "":
    case "lax":
      return "Lax";
    case "strict":
      return "Strict";
    case "none":
      return "None";
    default:
      throw new Error(`response: Cookie: same-site ${q(s)} is not lax, strict or none`);
  }
}

/**
 * readCookie reads name (required, non-empty), value, path (default "/"),
 * domain, max-age, secure and http-only (default true), same-site (default
 * lax). SameSite=None needs secure.
 */
export function readCookie(ctx: Context, specs: Specs, clear = false): ResponseCookie {
  const name = arg(ctx, specs, "name", tString);
  if (name === "") throw new Error(clear ? "response: ClearCookie: name is empty" : "response: Cookie: name is empty");
  const s = optStrings(ctx, specs, ...(clear ? ["path", "domain"] : ["value", "path", "domain", "same-site"]));
  const scope = { name, path: s["path"] || "/", domain: s["domain"] };
  if (clear) return { ...scope, value: "", maxAge: -1, secure: true, httpOnly: true, sameSite: "Lax" };
  const maxAge = optArg(ctx, specs, "max-age", tInt64) ?? 0;
  const secure = optBool(ctx, specs, "secure", true);
  const httpOnly = optBool(ctx, specs, "http-only", true);
  const sameSite = parseSameSite(s["same-site"]);
  if (sameSite === "None" && !secure) throw new Error("response: Cookie: same-site none needs secure");
  return {
    ...scope, value: s["value"], maxAge, secure, httpOnly, sameSite,
  };
}

/** isRedirectStatus reports whether s is a redirect status with a Location: 301, 302, 303, 307, 308. */
export function isRedirectStatus(s: number): boolean {
  return s === 301 || s === 302 || s === 303 || s === 307 || s === 308;
}

/**
 * hasDotDot reports whether any element of p, split on "/" and "\", is "..".
 * A File path built from request data ("uploads/" + name) must not climb out
 * of its directory with "../".
 */
export function hasDotDot(p: string): boolean {
  return p.split(/[/\\]/).some((el) => el === "..");
}

/**
 * builtinTypes is Go's mime package built-in table. Go also loads the
 * system's mime.types files; this port does not, so only these extensions are
 * known.
 */
const builtinTypes: Record<string, string> = {
  ".avif": "image/avif",
  ".css": "text/css; charset=utf-8",
  ".gif": "image/gif",
  ".htm": "text/html; charset=utf-8",
  ".html": "text/html; charset=utf-8",
  ".jpeg": "image/jpeg",
  ".jpg": "image/jpeg",
  ".js": "text/javascript; charset=utf-8",
  ".json": "application/json",
  ".mjs": "text/javascript; charset=utf-8",
  ".pdf": "application/pdf",
  ".png": "image/png",
  ".svg": "image/svg+xml",
  ".wasm": "application/wasm",
  ".webp": "image/webp",
  ".xml": "text/xml; charset=utf-8",
};

/** fileExt is Go's filepath.Ext (Unix): the suffix from the final "." of the last element, or "". */
export function fileExt(p: string): string {
  for (let i = p.length - 1; i >= 0 && p[i] !== "/"; i--) {
    if (p[i] === ".") return p.slice(i);
  }
  return "";
}

/** baseName is Go's filepath.Base (Unix): the last element, trailing slashes dropped; "" is ".", all slashes "/". */
export function baseName(p: string): string {
  if (p === "") return ".";
  const t = p.replace(/\/+$/, "");
  if (t === "") return "/";
  return t.slice(t.lastIndexOf("/") + 1);
}

/** contentTypeOf returns the media type known for name's extension, or application/octet-stream. */
export function contentTypeOf(name: string): string {
  const ext = fileExt(name);
  return builtinTypes[ext] ?? builtinTypes[ext.toLowerCase()] ?? "application/octet-stream";
}

/**
 * readFileData reads path or content (exactly one), filename (default: base
 * of path), content-type (default: contentTypeOf(filename)) and disposition
 * ("attachment" default, or "inline"). A path with a ".." element is an
 * error, so a path built from request data cannot climb out of its directory.
 */
export function readFileData(ctx: Context, specs: Specs): FileData {
  const s = optStrings(ctx, specs, "path", "content", "filename", "content-type", "disposition");
  const [, hasContent] = specsGet(specs, ctx, "content");
  const f: FileData = {
    path: s["path"], content: null, filename: s["filename"], contentType: s["content-type"], disposition: s["disposition"],
  };
  if ((f.path === "") === !hasContent) throw new Error("response: File: give exactly one of path and content");
  if (hasDotDot(f.path)) throw new Error(`response: File: path ${q(f.path)} has a ".." element`);
  if (hasContent) f.content = new TextEncoder().encode(s["content"]);
  else if (f.filename === "") f.filename = baseName(f.path);
  if (f.contentType === "") f.contentType = contentTypeOf(f.filename);
  if (f.disposition === "") f.disposition = "attachment";
  if (f.disposition !== "attachment" && f.disposition !== "inline") {
    throw new Error(`response: File: disposition ${q(f.disposition)} is not attachment or inline`);
  }
  return f;
}

const tokenChar = /^[!#$%&'*+\-.^_`|~0-9A-Za-z]+$/;

/**
 * canonicalHeaderKey is Go's http.CanonicalHeaderKey: the first letter and
 * each letter after "-" upper case, the rest lower case. A key with a
 * character that is not a token character is returned unchanged.
 */
export function canonicalHeaderKey(k: string): string {
  if (!tokenChar.test(k)) return k;
  let upper = true;
  let out = "";
  for (const c of k) {
    out += upper ? c.toUpperCase() : c.toLowerCase();
    upper = c === "-";
  }
  return out;
}
