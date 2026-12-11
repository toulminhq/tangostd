import { arg, type Context, type Specs } from "toulmin";
import { formatFloat } from "../internal/go-fmt.js";

/**
 * numArg reads the required input name as a number. Anything else, null
 * included, throws, and so does NaN or ±Inf: every comparison with NaN is
 * false, so "amount > max" would let a NaN amount pass as small.
 */
export function numArg(ctx: Context, specs: Specs, name: string): number {
  const v = arg(ctx, specs, name);
  if (typeof v !== "number") {
    throw new Error(`approve: input ${JSON.stringify(name)}: want a number, got ${Array.isArray(v) ? "array" : typeof v}`);
  }
  if (!Number.isFinite(v)) {
    throw new Error(`approve: input ${JSON.stringify(name)}: ${formatFloat(v)} is not a finite number`);
  }
  return v;
}
