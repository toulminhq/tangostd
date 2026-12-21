import type { Registry } from "tangine";

/** get returns the environment variable value for key, or "" when unset. */
export function get(key: string): string {
  return process.env[key] ?? "";
}

/** mustGet returns the environment variable value and throws when it is empty (Go panics). */
export function mustGet(key: string): string {
  const v = process.env[key] ?? "";
  if (v === "") throw new Error("required env var not set: " + key);
  return v;
}

/**
 * Funcs is empty: get and mustGet read process environment variables for
 * hand-written boot code. Infrastructure settings are not workflow inputs,
 * so they are not exposed to TANGDOWN documents.
 */
export const Funcs: Registry = {};
