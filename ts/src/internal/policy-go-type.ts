// goTypeName names a value's type the way Go's %T would, for error messages
// (same rules as tangine's internal goTypeName, which tangine does not
// export). Used by policy, feature and moderate. Internal: not exported.
import { isPlainObject } from "./check.js";

export function goTypeName(v: unknown): string {
  if (v === null || v === undefined) return "<nil>";
  switch (typeof v) {
    case "string": return "string";
    case "boolean": return "bool";
    case "bigint": return "int64";
    case "number": return Number.isInteger(v) ? "int64" : "float64";
    case "function": return "func";
  }
  if (Array.isArray(v)) return "[]any";
  if (v instanceof Uint8Array) return "[]byte";
  if (v instanceof Date) return "time.Time";
  if (isPlainObject(v)) return "map[string]any";
  return (v as object).constructor?.name ?? "object";
}
