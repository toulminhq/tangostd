// Comparison helpers behind the expression rules. Values are compared by
// their Go %v form (goSprint), as in the Go package.
import { goSprint } from "../internal/go-fmt.js";
import { isPlainObject } from "../internal/check.js";

/** isNil reports whether v is Go nil (null or undefined in TS). */
export function isNil(v: unknown): boolean {
  return v === null || v === undefined;
}

/** isEmptyValue: nil, an empty array/map/bytes, or a value whose %v form is "". */
export function isEmptyValue(v: unknown): boolean {
  if (isNil(v)) return true;
  if (Array.isArray(v) || v instanceof Uint8Array) return v.length === 0;
  if (v instanceof Map || v instanceof Set) return v.size === 0;
  if (isPlainObject(v)) return Object.keys(v).length === 0;
  return goSprint(v) === "";
}

/** foldRune mirrors Go's simple case folding closely enough for strings.EqualFold. */
function foldRune(c: string): string {
  const u = c.toUpperCase();
  return [...u].length === 1 ? u.toLowerCase() : c.toLowerCase();
}

/** equalFold mirrors Go's strings.EqualFold (rune-wise simple folding). */
export function equalFold(a: string, b: string): boolean {
  const ra = [...a];
  const rb = [...b];
  if (ra.length !== rb.length) return false;
  return ra.every((c, i) => c === rb[i] || foldRune(c) === foldRune(rb[i]));
}

/** compare evaluates op on lhs (present when ok) and rhs. */
export function compare(op: string, lhs: unknown, ok: boolean, rhs: unknown): boolean {
  switch (op) {
    case "is empty":
      return !ok || isEmptyValue(lhs);
    case "is not empty":
      return ok && !isEmptyValue(lhs);
    case "equals":
      return ok && !isNil(lhs) && !isNil(rhs) && goSprint(lhs) === goSprint(rhs);
    case "equals ignoring case":
      return ok && !isNil(lhs) && !isNil(rhs) && equalFold(goSprint(lhs), goSprint(rhs));
    case "is in":
      return isMember(lhs, ok, rhs);
    case "is greater than":
    case "is less than":
    case "is at most":
    case "is at least":
      return ok && compareNumeric(op, lhs, rhs);
    default:
      return false;
  }
}

export function compareNumeric(op: string, lhs: unknown, rhs: unknown): boolean {
  const [fv, tv, ok] = numbers(lhs, rhs);
  if (!ok) return false;
  return numericOp(op, fv, tv);
}

export function containsEqual(lhs: unknown, items: unknown[] | null): boolean {
  return (items ?? []).some((item) => compare("equals", lhs, true, item));
}

export function containsString(items: string[] | null, want: string): boolean {
  return (items ?? []).includes(want);
}

export function inCommaList(lhs: string, rhs: string): boolean {
  return rhs.split(",").some((item) => {
    const t = item.trim();
    return t !== "" && t === lhs;
  });
}

/**
 * isMember: a StringLister or a string array is matched exactly against the
 * %v form of lhs, any other array element by "equals", and anything else as
 * a comma list. A missing or nil lhs is never a member.
 */
export function isMember(lhs: unknown, ok: boolean, rhs: unknown): boolean {
  if (!ok || isNil(lhs)) return false;
  const lister = rhs as { stringList?: unknown };
  if (rhs !== null && typeof rhs === "object" && typeof lister.stringList === "function") {
    return containsString((rhs as { stringList(): string[] }).stringList(), goSprint(lhs));
  }
  if (Array.isArray(rhs)) return containsEqual(lhs, rhs);
  return inCommaList(goSprint(lhs), goSprint(rhs));
}

const floatRe = /^[+-]?(\d+(\.\d*)?|\.\d+)([eE][+-]?\d+)?$/;
const nonFiniteRe = /^[+-]?(inf|infinity|nan)$/i;

/** parseFloat64 mirrors strconv.ParseFloat(s, 64) for decimal input; null on a syntax error. */
export function parseFloat64(s: string): number | null {
  if (floatRe.test(s)) return Number(s);
  if (nonFiniteRe.test(s)) {
    const l = s.toLowerCase();
    if (l.endsWith("nan")) return NaN;
    return l.startsWith("-") ? -Infinity : Infinity;
  }
  return null;
}

/** numbers parses the %v forms of lhs and rhs as finite float64 values. */
export function numbers(lhs: unknown, rhs: unknown): [number, number, boolean] {
  const fv = parseFloat64(goSprint(lhs));
  const tv = parseFloat64(goSprint(rhs));
  if (fv === null || tv === null || !Number.isFinite(fv) || !Number.isFinite(tv)) return [0, 0, false];
  return [fv, tv, true];
}

export function numericOp(op: string, fv: number, tv: number): boolean {
  switch (op) {
    case "is greater than": return fv > tv;
    case "is less than": return fv < tv;
    case "is at most": return fv <= tv;
    default: return fv >= tv;
  }
}
