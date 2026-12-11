// marshalJSON mirrors Go encoding/json.Marshal closely enough for the cache,
// session and queue models: object keys are sorted (Go sorts map keys), and a
// value Go cannot encode throws instead of being dropped or turned into null.
// Internal: not exported from the package entry points.
import { isPlainObject } from "./check.js";

function unsupported(kind: string): Error {
  return new Error(`json: unsupported type: ${kind}`);
}

function normalize(v: unknown, top: boolean): unknown {
  if (v === null) return null;
  if (v === undefined) {
    if (top) throw unsupported("undefined");
    return null;
  }
  switch (typeof v) {
    case "string":
    case "boolean":
      return v;
    case "number":
      if (!Number.isFinite(v)) throw new Error(`json: unsupported value: ${String(v)}`);
      return v;
    case "bigint":
      throw unsupported("bigint");
    case "function":
      throw unsupported("func");
    case "symbol":
      throw unsupported("symbol");
  }
  if (v instanceof Uint8Array) return Buffer.from(v).toString("base64"); // Go: []byte → base64
  if (v instanceof Date) return v.toJSON();
  if (Array.isArray(v)) return v.map((x) => normalize(x, false));
  if (isPlainObject(v)) {
    const out: Record<string, unknown> = {};
    for (const k of Object.keys(v).sort()) {
      if (v[k] === undefined) continue;
      out[k] = normalize(v[k], false);
    }
    return out;
  }
  throw unsupported((v as object).constructor?.name ?? "object");
}

/** marshalJSON returns the JSON text of v with sorted keys; unsupported values throw. */
export function marshalJSON(v: unknown): string {
  return JSON.stringify(normalize(v, true));
}
