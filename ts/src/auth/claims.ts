// JWT claim-set JSON handling that keeps integers beyond 2^53 exact (Go:
// json.Number, claimsToMap, decodeJSONNumber, plainNumbers). Internal: not
// re-exported from the package entry point.
import { isPlainObject } from "../internal/check.js";

/** JsonNumber stands in for Go's json.Number: the number's JSON source text. */
export class JsonNumber {
  constructor(readonly raw: string) {}
  toString(): string {
    return this.raw;
  }
}

/** Claims is a decoded claim set (Go: jwt.MapClaims); numbers are JsonNumber. */
export type Claims = Record<string, unknown>;

function unsupported(kind: string): Error {
  return new Error(`json: unsupported type: ${kind}`);
}

/** quote is JSON.stringify for a string plus Go's HTML-safe escapes. */
function quote(s: string): string {
  return JSON.stringify(s)
    .replace(/</g, "\\u003c")
    .replace(/>/g, "\\u003e")
    .replace(/&/g, "\\u0026")
    .replace(/[\u2028]/g, "\\u2028")
    .replace(/[\u2029]/g, "\\u2029");
}

function encode(v: unknown): string {
  if (v === null || v === undefined) return "null";
  switch (typeof v) {
    case "string":
      return quote(v);
    case "boolean":
      return v ? "true" : "false";
    case "number":
      if (!Number.isFinite(v)) throw new Error(`json: unsupported value: ${String(v)}`);
      return JSON.stringify(v);
    case "bigint":
      return v.toString(10);
    case "function":
      throw unsupported("func");
    case "symbol":
      throw unsupported("symbol");
  }
  if (v instanceof JsonNumber) return v.raw;
  if (v instanceof Uint8Array) return quote(Buffer.from(v).toString("base64")); // Go: []byte → base64
  if (v instanceof Date) {
    if (Number.isNaN(v.getTime())) throw new Error("json: unsupported value: Invalid Date");
    return quote(v.toJSON());
  }
  if (Array.isArray(v)) return "[" + v.map((x) => encode(x)).join(",") + "]";
  const o = v as Record<string, unknown>;
  const parts: string[] = [];
  for (const k of Object.keys(o).sort()) {
    if (o[k] === undefined) continue;
    parts.push(quote(k) + ":" + encode(o[k]));
  }
  return "{" + parts.join(",") + "}";
}

/**
 * marshalJSON encodes v like Go's json.Marshal of a map: object keys sorted,
 * bigint and JsonNumber written as their digits, HTML characters escaped.
 * A function, symbol or non-finite number throws. Top-level undefined is
 * encoded as null.
 */
export function marshalJSON(v: unknown): string {
  return encode(v);
}

/**
 * decodeJSONNumber parses raw keeping every number as JsonNumber, so
 * integers beyond 2^53 (e.g. 9007199254740993) survive a round trip. Invalid
 * JSON throws.
 */
export function decodeJSONNumber(raw: string): unknown {
  return JSON.parse(raw, (_key: string, value: unknown, context?: { source?: string }) => {
    if (typeof value === "number" && context?.source !== undefined) return new JsonNumber(context.source);
    return value;
  });
}

function jsonKind(v: unknown): string {
  if (Array.isArray(v)) return "array";
  if (typeof v === "boolean") return "bool";
  if (v instanceof JsonNumber) return "number";
  return typeof v;
}

/**
 * claimsToMap converts the passthrough claims to a Claims map via a JSON
 * round trip, numbers kept as JsonNumber. null or undefined gives an empty
 * map. Claims that do not encode, or do not encode to a JSON object, throw.
 */
export function claimsToMap(input: unknown): Claims {
  if (input === null || input === undefined) return {};
  const decoded = decodeJSONNumber(marshalJSON(input));
  if (decoded === null) return {};
  if (!isPlainObject(decoded)) {
    throw new Error(`json: cannot unmarshal ${jsonKind(decoded)} into Go value of type jwt.MapClaims`);
  }
  return decoded;
}

const int64Min = -(2n ** 63n);
const int64Max = 2n ** 63n - 1n;

/**
 * plainNumbers returns v with every JsonNumber replaced: an integer that
 * fits int64 becomes a number when it is a safe integer and a bigint
 * otherwise (Go: int64); anything else becomes a float64 number. Plain
 * objects and arrays are rebuilt; other values are returned unchanged.
 */
export function plainNumbers(v: unknown): unknown {
  if (v instanceof JsonNumber) {
    if (/^-?\d+$/.test(v.raw)) {
      const b = BigInt(v.raw);
      if (b >= int64Min && b <= int64Max) {
        return b >= BigInt(Number.MIN_SAFE_INTEGER) && b <= BigInt(Number.MAX_SAFE_INTEGER) ? Number(b) : b;
      }
    }
    return Number(v.raw);
  }
  if (Array.isArray(v)) return v.map((e) => plainNumbers(e));
  if (isPlainObject(v)) {
    return Object.fromEntries(Object.entries(v).map(([k, e]) => [k, plainNumbers(e)]));
  }
  return v;
}
