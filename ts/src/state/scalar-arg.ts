import { specsGet, type Context, type Specs } from "toulmin";
import { scalarForm } from "./scalar-form.js";

/**
 * scalarArg reads the required input name and returns its scalarForm, so an
 * ID compares by value whatever its type (5 = "5"). A null or undefined value
 * gives "" — callers treat "" as never equal, so null is a value here and the
 * input is read with specsGet, not arg. A missing input, or a value that is
 * not a string or number, throws.
 */
export function scalarArg(ctx: Context, specs: Specs, name: string): string {
  const [v, ok] = specsGet(specs, ctx, name);
  if (!ok) throw new Error(`state: missing input ${JSON.stringify(name)}`);
  if (v === null || v === undefined) return "";
  const [s, sok] = scalarForm(v);
  if (!sok) throw new Error(`state: input ${JSON.stringify(name)}: want string or number, got ${typeName(v)}`);
  return s;
}

function typeName(v: unknown): string {
  if (Array.isArray(v)) return "array";
  if (typeof v === "object" && v !== null) return v.constructor?.name ?? "object";
  return typeof v;
}
