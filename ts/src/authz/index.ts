import { readFileSync } from "node:fs";
import { execFileSync } from "node:child_process";
import { tString } from "../internal/check.js";
import { FuncKind, arg, optArg, type Context, type Specs, type Registry } from "toulmin";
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
  state.path = "";
  state.policy = "";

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
  state.path = policyPath;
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

/** Evaluate a trusted policy with the OPA CLI. Missing OPA and every policy error deny access. */
export function Check(ctx: Context, specs: Specs): [number, unknown] {
  if (process.env.DISABLE_AUTHZ === "1") return [1, null];
  try {
    if (!state.path || !state.policy || readFileSync(state.path, "utf8") !== state.policy) {
      throw new Error("OPA policy missing or changed since initialization");
    }
    const request = {
      action: arg(ctx, specs, "action", tString),
      resource: arg(ctx, specs, "resource", tString),
      resource_id: optArg(ctx, specs, "resource-id", tString) ?? "",
      claims: optArg(ctx, specs, "claim") ?? {},
    };
    const owners = optArg(ctx, specs, "owners") ?? {};
    const record = (x: unknown) => x !== null && typeof x === "object" && [null, Object.prototype].includes(Object.getPrototypeOf(x));
    if (!record(owners) || !Object.values(owners).every(record)) throw new Error("invalid owners");
    const answer = execFileSync("opa", ["eval", "--data", state.path, "--stdin-input", "--format=json",
      "r := input.request; o := input.owners; data.authz.allow == true with input as r with data.owners as o"], {
      input: JSON.stringify({ request, owners }), encoding: "utf8", timeout: 10000, stdio: "pipe",
    });
    if (JSON.parse(answer).result?.[0]?.expressions?.at(-1)?.value !== true) throw new Error("forbidden");
    return [1, null];
  } catch (error) {
    return [-1, new Error(error instanceof Error && "cmd" in error ? "OPA evaluation failed" : String(error))];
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
