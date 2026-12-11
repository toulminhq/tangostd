// Go net/url escaping and encoding/base32 (no padding), so otpauth URIs and
// secrets match the Go packages byte for byte. Shared by mfa and crypto.
// Internal: not exported from the package entry points.

type Mode = "path" | "pathSegment" | "queryComponent";

function unreserved(c: number): boolean {
  return (
    (c >= 0x41 && c <= 0x5a) || // A-Z
    (c >= 0x61 && c <= 0x7a) || // a-z
    (c >= 0x30 && c <= 0x39) || // 0-9
    c === 0x2d || c === 0x5f || c === 0x2e || c === 0x7e // - _ . ~
  );
}

/** shouldEscape follows Go net/url shouldEscape for the three modes used here. */
function shouldEscape(c: number, mode: Mode): boolean {
  if (unreserved(c)) return false;
  if ("$&+,/:;=?@".includes(String.fromCharCode(c))) {
    switch (mode) {
      case "path":
        return c === 0x3f; // ?
      case "pathSegment":
        return c === 0x2f || c === 0x3b || c === 0x2c || c === 0x3f; // / ; , ?
      case "queryComponent":
        return true;
    }
  }
  return true;
}

function escape(s: string, mode: Mode): string {
  let out = "";
  for (const b of Buffer.from(s, "utf8")) {
    if (b === 0x20 && mode === "queryComponent") out += "+";
    else if (shouldEscape(b, mode)) out += "%" + b.toString(16).toUpperCase().padStart(2, "0");
    else out += String.fromCharCode(b);
  }
  return out;
}

/** goPathEscape is Go url.PathEscape (one path segment). */
export function goPathEscape(s: string): string {
  return escape(s, "pathSegment");
}

/** goEscapedPath is Go url.URL.EscapedPath for a Path without RawPath. */
export function goEscapedPath(s: string): string {
  return escape(s, "path");
}

/** goQueryEscape is Go url.QueryEscape. */
export function goQueryEscape(s: string): string {
  return escape(s, "queryComponent");
}

function sortedPairs(v: Record<string, string>): [string, string][] {
  return Object.keys(v)
    .sort((a, b) => (a < b ? -1 : a > b ? 1 : 0))
    .map((k) => [k, v[k]]);
}

/** goValuesEncode is Go url.Values.Encode for single-valued keys: sorted, QueryEscape. */
export function goValuesEncode(v: Record<string, string>): string {
  return sortedPairs(v)
    .map(([k, x]) => goQueryEscape(k) + "=" + goQueryEscape(x))
    .join("&");
}

/** goPathEscapeQuery is pquerna/otp internal.EncodeQuery: sorted, PathEscape. */
export function goPathEscapeQuery(v: Record<string, string>): string {
  return sortedPairs(v)
    .map(([k, x]) => goPathEscape(k) + "=" + goPathEscape(x))
    .join("&");
}

export const stdBase32Alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";
export const lowerBase32Alphabet = "abcdefghijklmnopqrstuvwxyz234567";

/** base32NoPad is Go base32.NewEncoding(alphabet).WithPadding(NoPadding).EncodeToString. */
export function base32NoPad(data: Uint8Array, alphabet: string = stdBase32Alphabet): string {
  let out = "";
  let bits = 0;
  let value = 0;
  for (const b of data) {
    value = (value << 8) | b;
    bits += 8;
    while (bits >= 5) {
      out += alphabet[(value >>> (bits - 5)) & 31];
      bits -= 5;
    }
    value &= (1 << bits) - 1;
  }
  if (bits > 0) out += alphabet[(value << (5 - bits)) & 31];
  return out;
}
