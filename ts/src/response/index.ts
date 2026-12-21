import { FuncKind, type Registry } from "tangine";
import { ClearCookie, Cookie, File, Header, JSON, JSONStatus, NoContent, Redirect } from "./dos.js";

export { ClearCookie, Cookie, File, Header, JSON, JSONStatus, NoContent, Redirect } from "./dos.js";
export {
  CtxKey, from, KindFile, KindJSON, KindNoContent, KindRedirect, Value,
  type FileData, type Kind, type ResponseCookie, type SameSite,
} from "./value.js";

/**
 * Funcs lists the functions TANGDOWN documents may call from this package. JSON
 * takes any input names (the `in:` wildcard): they are the response fields.
 */
export const Funcs: Registry = {
  JSON: { fn: JSON, kind: FuncKind.Do, usage: `
in:
  "*": any
` },
  JSONStatus: { fn: JSONStatus, kind: FuncKind.Do, usage: `
in:
  status: int64
  body: map[string]any
` },
  NoContent: { fn: NoContent, kind: FuncKind.Do },
  Redirect: { fn: Redirect, kind: FuncKind.Do, usage: `
in:
  location: string
  status: int64
` },
  File: { fn: File, kind: FuncKind.Do, usage: `
in:
  path: string
  content: string
  filename: string
  content-type: string
  disposition: string
` },
  Cookie: { fn: Cookie, kind: FuncKind.Do, usage: `
in:
  name: string
  value: string
  max-age: int64
  path: string
  domain: string
  secure: bool
  http-only: bool
  same-site: string
` },
  ClearCookie: { fn: ClearCookie, kind: FuncKind.Do, usage: `
in:
  name: string
  path: string
  domain: string
` },
  Header: { fn: Header, kind: FuncKind.Do, usage: `
in:
  name: string
  value: string
` },
};
