// Package-internal helpers of policy (not re-exported from index.ts).
import { specsGet, type Context, type Specs, type TypeCheck } from "toulmin";
import { isPlainObject } from "../internal/check.js";
import { goTypeName } from "../internal/policy-go-type.js";

/** RateLimiter reports whether a key (client IP) is currently limited. */
export interface RateLimiter {
  isLimited(key: string): boolean;
}

/** tRateLimiter: any object with an isLimited method (Go: the RateLimiter interface). */
export const tRateLimiter: TypeCheck<RateLimiter> = {
  name: "RateLimiter",
  is: (v): v is RateLimiter =>
    typeof v === "object" && v !== null && typeof (v as { isLimited?: unknown }).isLimited === "function",
};

/** tStringMap: a plain object whose values are all strings (Go: map[string]string). */
export const tStringMap: TypeCheck<Record<string, string>> = {
  name: "map[string]string",
  is: (v): v is Record<string, string> => isPlainObject(v) && Object.values(v).every((x) => typeof x === "string"),
};

/** isNilValue: null or undefined (TS has no typed nil, so a nil pointer/map is null). */
export function isNilValue(v: unknown): boolean {
  return v === null || v === undefined;
}

/** plainDecimal writes a finite number without an exponent (Go: strconv 'f', -1). */
function plainDecimal(x: number): string {
  const s = String(x);
  if (!s.includes("e")) return s;
  const neg = x < 0;
  const m = /^(\d)(?:\.(\d+))?e([+-]\d+)$/.exec(String(Math.abs(x)));
  if (!m) return s;
  const digits = m[1] + (m[2] ?? "");
  const pos = 1 + Number(m[3]);
  let out: string;
  if (pos <= 0) out = "0." + "0".repeat(-pos) + digits;
  else if (pos >= digits.length) out = digits + "0".repeat(pos - digits.length);
  else out = digits.slice(0, pos) + "." + digits.slice(pos);
  return (neg ? "-" : "") + out;
}

/**
 * scalarForm writes a string or number as the text it compares by: a string
 * as is, an integer in decimal, a bigint in decimal, any other number in plain
 * decimal without an exponent. Anything else (null, bool, array, object) is
 * not a scalar.
 */
export function scalarForm(v: unknown): [string, boolean] {
  switch (typeof v) {
    case "string": return [v, true];
    case "bigint": return [v.toString(), true];
    case "number":
      if (Number.isNaN(v)) return ["NaN", true];
      if (v === Infinity) return ["+Inf", true];
      if (v === -Infinity) return ["-Inf", true];
      return [plainDecimal(v), true];
    default: return ["", false];
  }
}

/**
 * scalarArg reads the input name as its scalar text (see scalarForm). A
 * missing input is an error; a null value is "" with no error; a value that
 * is not a string or number is an error.
 */
export function scalarArg(ctx: Context, specs: Specs, name: string): string {
  const [v, ok] = specsGet(specs, ctx, name);
  if (!ok) throw new Error(`policy: missing input ${JSON.stringify(name)}`);
  if (isNilValue(v)) return "";
  const [s, isScalar] = scalarForm(v);
  if (!isScalar) throw new Error(`policy: input ${JSON.stringify(name)}: want string or number, got ${goTypeName(v)}`);
  return s;
}

function parseIPv4(s: string): number[] | null {
  const parts = s.split(".");
  if (parts.length !== 4) return null;
  const out: number[] = [];
  for (const p of parts) {
    if (!/^(0|[1-9]\d{0,2})$/.test(p)) return null;
    const n = Number(p);
    if (n > 255) return null;
    out.push(n);
  }
  return out;
}

function parseGroups(s: string): number[] | null {
  if (s === "") return [];
  const parts = s.split(":");
  const out: number[] = [];
  for (let i = 0; i < parts.length; i++) {
    const p = parts[i];
    if (i === parts.length - 1 && p.includes(".")) {
      const v4 = parseIPv4(p);
      if (!v4) return null;
      out.push((v4[0] << 8) | v4[1], (v4[2] << 8) | v4[3]);
      continue;
    }
    if (!/^[0-9a-fA-F]{1,4}$/.test(p)) return null;
    out.push(parseInt(p, 16));
  }
  return out;
}

/**
 * ipKey parses an IPv4 or IPv6 address (with optional %zone) the way Go's
 * netip.ParseAddr does and returns a canonical key, with an IPv4-mapped IPv6
 * address unmapped to its IPv4 form. null when s is not an IP address.
 */
function ipKey(s: string): string | null {
  const v4 = parseIPv4(s);
  if (v4) return "4:" + v4.join(".");
  if (!s.includes(":")) return null;
  let zone = "";
  const pct = s.indexOf("%");
  if (pct >= 0) {
    zone = s.slice(pct + 1);
    if (zone === "") return null;
    s = s.slice(0, pct);
  }
  let groups: number[];
  const halves = s.split("::");
  if (halves.length > 2) return null;
  if (halves.length === 2) {
    const head = parseGroups(halves[0]);
    const tail = parseGroups(halves[1]);
    if (!head || !tail || head.length + tail.length > 7) return null;
    groups = [...head, ...new Array<number>(8 - head.length - tail.length).fill(0), ...tail];
  } else {
    const g = parseGroups(s);
    if (!g || g.length !== 8) return null;
    groups = g;
  }
  if (groups.slice(0, 5).every((x) => x === 0) && groups[5] === 0xffff) {
    return "4:" + [groups[6] >> 8, groups[6] & 0xff, groups[7] >> 8, groups[7] & 0xff].join(".");
  }
  return "6:" + groups.join(":") + (zone ? "%" + zone : "");
}

/**
 * sameIP reports whether a and b are the same address: both parse as IPs and
 * are equal after unmapping IPv4-mapped IPv6, or either does not parse and
 * the strings are equal. An empty string matches nothing.
 */
export function sameIP(a: string, b: string): boolean {
  if (a === "" || b === "") return false;
  const ka = ipKey(a);
  const kb = ipKey(b);
  if (ka === null || kb === null) return a === b;
  return ka === kb;
}
