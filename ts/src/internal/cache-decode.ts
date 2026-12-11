// stringValue stands in for Go json.Unmarshal into a string destination,
// shared by the cache and session Get do functions.
// Internal: not exported from the package entry points.

function jsonKind(v: unknown): string {
  if (Array.isArray(v)) return "array";
  if (v === null) return "null";
  if (typeof v === "object") return "object";
  return typeof v;
}

/** stringValue returns v when it is a string, otherwise throws like Go's decode error. */
export function stringValue(v: unknown): string {
  if (typeof v !== "string") throw new Error(`json: cannot unmarshal ${jsonKind(v)} into Go value of type string`);
  return v;
}
