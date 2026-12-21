// Type checks that stand in for Go's tangine.Arg[T] type parameter.
// Internal: not exported from the package entry points.
import type { TypeCheck } from "tangine";

function isPlainObject(v: unknown): v is Record<string, unknown> {
  if (typeof v !== "object" || v === null || Array.isArray(v)) return false;
  const p = Object.getPrototypeOf(v);
  return p === Object.prototype || p === null;
}

export const tString: TypeCheck<string> = { name: "string", is: (v): v is string => typeof v === "string" };
export const tBool: TypeCheck<boolean> = { name: "bool", is: (v): v is boolean => typeof v === "boolean" };
/** int64: an integer-valued number or a bigint that fits a safe integer is returned as number. */
export const tInt64: TypeCheck<number> = { name: "int64", is: (v): v is number => typeof v === "number" && Number.isInteger(v) };
/** int: same runtime check as int64. */
export const tInt: TypeCheck<number> = { name: "int", is: (v): v is number => typeof v === "number" && Number.isInteger(v) };
/** float64: any number (TS cannot tell int64 from float64 at runtime). */
export const tFloat64: TypeCheck<number> = { name: "float64", is: (v): v is number => typeof v === "number" };
export const tMap: TypeCheck<Record<string, unknown>> = { name: "map[string]any", is: isPlainObject };
export const tArray: TypeCheck<unknown[]> = { name: "[]any", is: (v): v is unknown[] => Array.isArray(v) };
export const tStringArray: TypeCheck<string[]> = {
  name: "[]string",
  is: (v): v is string[] => Array.isArray(v) && v.every((x) => typeof x === "string"),
};
export const tBytes: TypeCheck<Uint8Array> = { name: "[]byte", is: (v): v is Uint8Array => v instanceof Uint8Array };
export const tTime: TypeCheck<Date> = { name: "time.Time", is: (v): v is Date => v instanceof Date };

export { isPlainObject };
