import { arg, findSpec, type Context, type Specs, type TypeCheck } from "toulmin";
import { formatFloat } from "../internal/go-fmt.js";
import { DiscountSpec } from "./specs.js";

/** tDiscount accepts a DiscountSpec instance (Go *DiscountSpec). */
export const tDiscount: TypeCheck<DiscountSpec> = {
  name: "*DiscountSpec",
  is: (v): v is DiscountSpec => v instanceof DiscountSpec,
};

/**
 * discountArg returns the attached typed DiscountSpec, else the discount
 * input. A missing, mistyped or null discount input throws.
 */
export function discountArg(ctx: Context, specs: Specs): DiscountSpec {
  const db = findSpec(specs, "DiscountSpec");
  if (db instanceof DiscountSpec) return db;
  return arg(ctx, specs, "discount", tDiscount);
}

/**
 * numArg reads the required input name as a number. Anything else, null
 * included, throws, and so does NaN or ±Inf (every comparison with NaN is
 * false).
 */
export function numArg(ctx: Context, specs: Specs, name: string): number {
  const v = arg(ctx, specs, name);
  if (typeof v !== "number") {
    throw new Error(`price: input ${JSON.stringify(name)}: want a number, got ${Array.isArray(v) ? "array" : typeof v}`);
  }
  if (!Number.isFinite(v)) {
    throw new Error(`price: input ${JSON.stringify(name)}: ${formatFloat(v)} is not a finite number`);
  }
  return v;
}
