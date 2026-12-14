import { isNativeError } from "node:util/types";
import { tString, tMap } from "../internal/check.js";
import { FuncKind, arg, optArg, type Context, type Specs, type Registry, type RuleFunc } from "toulmin";
import type { OwnershipMapping } from "./ownership-mapping.js";
import { state } from "./state.js";

export type { OwnershipMapping } from "./ownership-mapping.js";

/** Install a trusted, synchronous host rule. Never retain a previous policy on failed initialization. */
export function init(policy: RuleFunc | null, ownerships: OwnershipMapping[] | null): void {
  state.ownerships = ownerships;
  state.policy = null;
  if (policy === null && process.env.DISABLE_AUTHZ === "1") return;
  if (typeof policy !== "function") throw new Error("authorization policy rule is required");
  state.policy = policy;
}

/**
 * ownerships returns the registered @ownership mappings so validators and
 * codegen can enumerate required owner-lookup queries without reaching into
 * package-private state.
 */
export function ownerships(): OwnershipMapping[] | null {
  return state.ownerships;
}

/** Validate inputs before handing the original context and backing to the host. */
export function Check(ctx: Context, specs: Specs): [number, unknown] {
  if (process.env.DISABLE_AUTHZ === "1") return [1, null];
  try {
    const policy = state.policy;
    if (!policy) throw new Error("authorization policy is not initialized");
    arg(ctx, specs, "action", tString);
    arg(ctx, specs, "resource", tString);
    optArg(ctx, specs, "resource-id", tString);
    optArg(ctx, specs, "claim");
    const owners = optArg(ctx, specs, "owners", tMap);
    if (owners && !Object.values(owners).every(tMap.is)) throw new Error("invalid owners");

    const result = policy(ctx, specs);
    if (!Array.isArray(result) || result.length !== 2) throw new Error("invalid authorization verdict");
    const [verdict, evidence] = result;
    if (isNativeError(evidence)) return [-1, evidence];
    if (verdict !== 1) throw new Error("forbidden");
    return [1, null];
  } catch (error) {
    return [-1, isNativeError(error) ? error : new Error("authorization policy failed")];
  }
}

export const Funcs: Registry = {
  Check: { fn: Check, kind: FuncKind.Rule, usage: `
in:
  action: string
  resource: string
  resource-id: string
  claim: any
  owners: map[string]map[string]any
` },
};
