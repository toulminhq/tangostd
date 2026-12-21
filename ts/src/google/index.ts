import { FuncKind, type Registry } from "tangine";
import { FetchTokeninfo, ValidateClaims } from "./dos.js";

export { FetchTokeninfo, ValidateClaims } from "./dos.js";
export { init } from "./client.js";

/** Funcs lists the functions TANGDOWN documents may call from this package. */
export const Funcs: Registry = {
  FetchTokeninfo: { fn: FetchTokeninfo, kind: FuncKind.Do, usage: `
in:
  id-token: string
  base-url-env: string
out:
  tokeninfo: map[string]any
` },
  ValidateClaims: { fn: ValidateClaims, kind: FuncKind.Do, usage: `
in:
  tokeninfo: map[string]any
  client-id-env: string
out:
  google: map[string]any
` },
};
