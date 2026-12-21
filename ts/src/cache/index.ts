import { arg, FuncKind, specsSet, type Context, type Registry, type Specs } from "tangine";
import { tInt64, tString } from "../internal/check.js";
import { stringValue } from "../internal/cache-decode.js";
import { requireModel } from "./model.js";

export {
  init,
  newMemoryCache,
  type CacheModel,
  type DeleteRequest,
  type DeleteResponse,
  type GetRequest,
  type GetResponse,
  type SetRequest,
  type SetResponse,
} from "./model.js";

/**
 * Set stores value under key in the package model (see init) for ttl
 * seconds. The model JSON-encodes the value. Inputs: key, value (string), ttl
 * (int64 seconds). A missing or mistyped input, or a model failure, throws.
 * Calling it before init (no model configured) throws.
 */
export async function Set(ctx: Context, specs: Specs): Promise<void> {
  const key = arg(ctx, specs, "key", tString);
  const value = arg(ctx, specs, "value", tString);
  const ttl = arg(ctx, specs, "ttl", tInt64);
  const model = requireModel();
  await model.set(key, value, ttl * 1000);
}

/**
 * Get reads key from the package model (see init) and writes the stored
 * string, decoded back from the model's JSON, to the output value. A missing
 * or expired key is a cache miss, not an error: Get writes nothing, so a miss
 * differs from a stored "". A missing or mistyped input, a stored value that
 * is not a string, or a model failure throws. Calling it before init throws.
 */
export async function Get(ctx: Context, specs: Specs): Promise<void> {
  const key = arg(ctx, specs, "key", tString);
  const model = requireModel();
  const r = await model.get(key);
  if (!r.found) return;
  specsSet(specs, ctx, "value", stringValue(r.value));
}

/**
 * Delete removes key from the package model (see init). A key that is absent
 * is not an error. A missing or mistyped input, or a model failure, throws.
 * Calling it before init throws.
 */
export async function Delete(ctx: Context, specs: Specs): Promise<void> {
  const key = arg(ctx, specs, "key", tString);
  const model = requireModel();
  await model.delete(key);
}

/** Funcs lists the functions TANGDOWN documents may call from this package. */
export const Funcs: Registry = {
  Set: {
    fn: Set,
    kind: FuncKind.Do,
    usage: `
in:
  key: string
  value: string
  ttl: int64
`,
  },
  Get: {
    fn: Get,
    kind: FuncKind.Do,
    usage: `
in:
  key: string
out:
  value: string
`,
  },
  Delete: {
    fn: Delete,
    kind: FuncKind.Do,
    usage: `
in:
  key: string
`,
  },
};
