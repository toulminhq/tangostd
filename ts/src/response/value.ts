import type { Context } from "tangine";

/**
 * CtxKey is the reserved ctx key under which the do functions keep the Value.
 * Hosts read it with from; TANGDOWN documents should not write ctx["response"]
 * themselves.
 */
export const CtxKey = "response";

/**
 * Kind is what a workflow answers with; the last response-kind do called
 * wins. The empty Kind ("") means no kind do ran (only Header/Cookie, or
 * nothing).
 */
export type Kind = "" | "json" | "no-content" | "redirect" | "file";
/** KindJSON answers body as JSON (JSON, JSONStatus). */
export const KindJSON: Kind = "json";
/** KindNoContent answers 204 with no body (NoContent). */
export const KindNoContent: Kind = "no-content";
/** KindRedirect answers status with a Location header (Redirect). */
export const KindRedirect: Kind = "redirect";
/** KindFile answers file as a download or inline stream (File). */
export const KindFile: Kind = "file";

/** SameSite is a cookie's SameSite attribute, spelled as in Set-Cookie (Go: http.SameSite). */
export type SameSite = "Lax" | "Strict" | "None";

/**
 * ResponseCookie is one Set-Cookie of the response (Go: *http.Cookie, the
 * fields the response package sets). maxAge 0 means a session cookie and a
 * negative maxAge deletes the cookie (rendered as Max-Age=0).
 */
export interface ResponseCookie {
  name: string;
  value: string;
  path: string;
  domain: string;
  maxAge: number;
  secure: boolean;
  httpOnly: boolean;
  sameSite: SameSite;
}

/**
 * FileData is the file of a KindFile response. Exactly one of path (a local
 * file the host serves) and content (the bytes, e.g. file.Download's body) is
 * set. filename is the download name (default: the base name of path),
 * contentType the media type (default: by filename's extension, else
 * application/octet-stream), disposition "attachment" (default) or "inline".
 */
export interface FileData {
  path: string;
  content: Uint8Array | null;
  filename: string;
  contentType: string;
  disposition: string;
}

/** emptyFileData is FileData's zero value. */
export function emptyFileData(): FileData {
  return { path: "", content: null, filename: "", contentType: "", disposition: "" };
}

/**
 * Value is the response a workflow builds under the reserved ctx key
 * "response" (read it with from). A response-kind do (JSON, JSONStatus,
 * NoContent, Redirect, File) sets kind and replaces status, body, location and
 * file; Header and Cookie/ClearCookie add to headers and cookies, which every
 * do keeps, so they survive in any call order.
 *
 * status 0 means the host answers with the operation's OpenAPI success
 * status. body is set for KindJSON, location for KindRedirect, file for
 * KindFile. headers is keyed by the canonical header name (Go:
 * http.Header), each with its values in the order added.
 */
export class Value {
  kind: Kind;
  status: number;
  body: Record<string, unknown> | null;
  location: string;
  file: FileData;
  headers: Record<string, string[]> | null;
  cookies: ResponseCookie[] | null;
  constructor(v: Partial<Value> = {}) {
    this.kind = v.kind ?? "";
    this.status = v.status ?? 0;
    this.body = v.body ?? null;
    this.location = v.location ?? "";
    this.file = v.file ?? emptyFileData();
    this.headers = v.headers ?? null;
    this.cookies = v.cookies ?? null;
  }
}

/**
 * from returns the Value kept under ctx["response"]. ok is false (and the
 * Value empty) when no response do ran or the key holds something else.
 */
export function from(ctx: Context): [Value, boolean] {
  const v = ctx.get(CtxKey);
  if (v instanceof Value) return [v, true];
  return [new Value(), false];
}
