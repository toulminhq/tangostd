import { readFileSync } from "node:fs";
import type { Registry } from "toulmin";
import type { OwnershipMapping } from "./ownership-mapping.js";
import { state } from "./state.js";

export type { OwnershipMapping } from "./ownership-mapping.js";

/**
 * init initializes the global authz state by loading the OPA policy from
 * policyPath, or from OPA_POLICY_PATH when policyPath is empty. When
 * DISABLE_AUTHZ=1, init only stores ownerships. Throws where Go returns an
 * error.
 *
 * Ownership lookups are the caller's responsibility. ownerships is kept as a
 * meta-table that validators and codegen can read through ownerships(); no
 * database is queried.
 */
export function init(policyPath: string, ownerships: OwnershipMapping[] | null): void {
  state.ownerships = ownerships;

  if (process.env.DISABLE_AUTHZ === "1") return;

  if (policyPath === "") policyPath = process.env.OPA_POLICY_PATH ?? "";
  if (policyPath === "") {
    throw new Error("OPA policy path is required (pass argument or set OPA_POLICY_PATH; set DISABLE_AUTHZ=1 to skip)");
  }

  let policyData: string;
  try {
    policyData = readFileSync(policyPath, "utf8");
  } catch (err) {
    throw new Error(`read OPA policy ${policyPath}: ${(err as Error).message}`, { cause: err });
  }
  state.policy = policyData;
}

/**
 * ownerships returns the registered @ownership mappings so validators and
 * codegen can enumerate required owner-lookup queries without reaching into
 * package-private state.
 */
export function ownerships(): OwnershipMapping[] | null {
  return state.ownerships;
}

/**
 * Funcs is empty: Go's only rule, Check, evaluates an OPA/rego policy and has
 * no JS equivalent, so it is not ported.
 */
export const Funcs: Registry = {};
