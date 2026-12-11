import { isIPv4 } from "node:net";
import { currentFetch } from "./client.js";
import { defaultBaseURL, maxBodyLen } from "./consts.js";
import { goTrimSpace } from "./text.js";

/**
 * Tokeninfo is the JSON body Google's tokeninfo endpoint returns; every claim
 * is a string there (emailVerified is "true"/"false", exp is Unix seconds).
 */
export interface Tokeninfo {
  iss: string;
  aud: string;
  sub: string;
  email: string;
  emailVerified: string;
  exp: string;
  name: string;
}

/** tokeninfoFields maps each JSON key to its Tokeninfo field, in Go struct order. */
const tokeninfoFields: [string, keyof Tokeninfo][] = [
  ["iss", "iss"],
  ["aud", "aud"],
  ["sub", "sub"],
  ["email", "email"],
  ["email_verified", "emailVerified"],
  ["exp", "exp"],
  ["name", "name"],
];

/**
 * baseURL reads the tokeninfo base address from process.env[envName]
 * (trimmed, trailing slashes removed), falling back to defaultBaseURL when
 * envName is empty or the variable is unset. Only the address changes; the
 * claims are still validated by ValidateClaims.
 */
export function baseURL(envName: string): string {
  if (envName === "") return defaultBaseURL;
  const base = goTrimSpace(process.env[envName] ?? "").replace(/\/+$/, "");
  return base === "" ? defaultBaseURL : base;
}

/**
 * allowedTokeninfoURL reports whether u may be asked to vouch for an ID
 * token: any https address, or plain http only on a loopback host
 * (localhost, 127.0.0.0/8, ::1, or ::1's IPv4-mapped 127.0.0.0/8) for a
 * local mock. FetchTokeninfo trusts the answer as Google's, so an http
 * address on the network would let anyone on the path forge a tokeninfo
 * answer.
 */
export function allowedTokeninfoURL(u: URL): boolean {
  switch (u.protocol) {
    case "https:":
      return true;
    case "http:": {
      const host = u.hostname;
      if (host === "localhost") return true;
      if (isIPv4(host)) return host.startsWith("127.");
      // WHATWG URL serializes IPv6 hosts bracketed and compressed.
      return host === "[::1]" || /^\[::ffff:7f[0-9a-f]{2}:[0-9a-f]{1,4}\]$/.test(host);
    }
    default:
      return false;
  }
}

/**
 * decodeTokeninfo reads a tokeninfo JSON body the way Go's json.Decode does
 * into the tokeninfo struct: null gives every claim "", other non-objects are
 * an error, keys match a field exactly or else case-insensitively, a null
 * value leaves the field unchanged, a non-string value is an error, and
 * unknown keys are ignored.
 */
export function decodeTokeninfo(text: string): Tokeninfo {
  const info: Tokeninfo = { iss: "", aud: "", sub: "", email: "", emailVerified: "", exp: "", name: "" };
  const v: unknown = JSON.parse(text);
  if (v === null) return info;
  if (typeof v !== "object" || Array.isArray(v)) {
    throw new Error(`json: cannot unmarshal ${Array.isArray(v) ? "array" : typeof v} into Go value of type google.tokeninfo`);
  }
  for (const [k, val] of Object.entries(v as Record<string, unknown>)) {
    const f = tokeninfoFields.find(([j]) => j === k) ?? tokeninfoFields.find(([j]) => j.toLowerCase() === k.toLowerCase());
    if (!f || val === null) continue;
    if (typeof val !== "string") {
      throw new Error(`json: cannot unmarshal ${Array.isArray(val) ? "array" : typeof val} into Go struct field tokeninfo.${f[0]} of type string`);
    }
    info[f[1]] = val;
  }
  return info;
}

/** readLimited reads at most limit bytes of the response body as UTF-8 text (Go: io.LimitReader). */
async function readLimited(resp: Response, limit: number): Promise<string> {
  if (!resp.body) return "";
  const reader = resp.body.getReader();
  const chunks: Uint8Array[] = [];
  let n = 0;
  try {
    while (n < limit) {
      const { done, value } = await reader.read();
      if (done) break;
      const part = value.subarray(0, limit - n);
      chunks.push(part);
      n += part.length;
    }
  } finally {
    await reader.cancel().catch(() => undefined);
  }
  return new TextDecoder().decode(Buffer.concat(chunks));
}

/**
 * getTokeninfo asks Google (base) to verify token's signature and expiry.
 * token must already be JWT-shaped (isJWTShape), so it is put in the query
 * as is. base must be https, or http on a loopback host
 * (allowedTokeninfoURL). A bad address, a transport error, a status other
 * than 200, or a body that does not decode within maxBodyLen bytes is an
 * error (thrown). signal aborts the request.
 */
export async function getTokeninfo(base: string, token: string, signal?: AbortSignal): Promise<Tokeninfo> {
  const u = new URL(base + "/tokeninfo?id_token=" + token);
  if (!allowedTokeninfoURL(u)) {
    throw new Error(`google tokeninfo: base ${JSON.stringify(base)} is neither https nor a loopback http address`);
  }
  const resp = await currentFetch()(u, { method: "GET", signal });
  if (resp.status !== 200) {
    await resp.body?.cancel().catch(() => undefined);
    throw new Error(`google tokeninfo: status ${resp.status}`);
  }
  const text = await readLimited(resp, maxBodyLen);
  try {
    return decodeTokeninfo(text);
  } catch (e) {
    throw new Error(`google tokeninfo: decode: ${(e as Error).message}`, { cause: e });
  }
}
