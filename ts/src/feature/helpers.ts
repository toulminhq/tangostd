// Package-internal helpers of feature (not re-exported from index.ts).
import { specsGet, type Context, type Spec, type Specs } from "toulmin";
import { isPlainObject } from "../internal/check.js";
import { formatFloat } from "../internal/go-fmt.js";
import { goTypeName } from "../internal/policy-go-type.js";

/**
 * argNum reads the input name as a number. A number or bigint is accepted; a
 * missing input or any other type (null included) is an error, and so is NaN
 * or ±Infinity.
 */
export function argNum(ctx: Context, specs: Specs, name: string): number {
  const [v, ok] = specsGet(specs, ctx, name);
  if (!ok) throw new Error(`feature: missing input ${JSON.stringify(name)}`);
  let n: number;
  if (typeof v === "number") n = v;
  else if (typeof v === "bigint") n = Number(v);
  else throw new Error(`feature: input ${JSON.stringify(name)}: want a number, got ${goTypeName(v)}`);
  if (!Number.isFinite(n)) throw new Error(`feature: input ${JSON.stringify(name)}: ${formatFloat(n)} is not a finite number`);
  return n;
}

/** specOf returns the first element of specs that is an instance of cls (Go: specOf[T]). */
export function specOf<T extends Spec>(specs: Specs | null | undefined, cls: abstract new (...a: never[]) => T): T | null {
  for (const sp of specs ?? []) {
    if (sp instanceof cls) return sp;
  }
  return null;
}

/**
 * sameAttr reports whether an attribute value equals the wanted value: both
 * null, or the same type and ===. Arrays and plain objects never match (Go:
 * slices and maps are not comparable).
 */
export function sameAttr(a: unknown, b: unknown): boolean {
  const na = a === null || a === undefined;
  const nb = b === null || b === undefined;
  if (na || nb) return na && nb;
  if (typeof a !== typeof b) return false;
  if (Array.isArray(a) || Array.isArray(b) || isPlainObject(a) || isPlainObject(b)) return false;
  return a === b;
}

/** hashPercentage maps a user ID to [0, 1) with 32-bit FNV-1a over its UTF-8 bytes. */
export function hashPercentage(userID: string): number {
  let h = 2166136261;
  for (const byte of new TextEncoder().encode(userID)) {
    h ^= byte;
    h = Math.imul(h, 16777619) >>> 0;
  }
  return (h >>> 0) / 4294967296;
}
