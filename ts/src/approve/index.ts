import { arg, findSpec, FuncKind, type Context, type Registry, type Specs } from "toulmin";
import { tMap, tString } from "../internal/check.js";
import { numArg } from "./num-arg.js";
import { ApproverSpec, ThresholdSpec } from "./specs.js";
import { tBudget, tOrgTree } from "./types.js";

export { ApproverSpec, ThresholdSpec } from "./specs.js";
export type { Budget, OrgTree } from "./types.js";
export {
  Flow, newFlow,
  type ApprovalRequest, type ApprovalContext, type Step, type StepResult, type FlowResult, type StepContextFunc,
} from "./flow.js";

/**
 * HasApprovalRole is a rule: +1 when approver-role is not empty and equals
 * the wanted role, -1 otherwise (an approver without a role never matches an
 * empty wanted role). The wanted role is the role of a typed ApproverSpec when
 * one is attached (타입 Spec ApproverSpec로도 받는다), else the role input. A
 * missing or mistyped input is -1 with the input error as evidence.
 */
export function HasApprovalRole(ctx: Context, specs: Specs): [number, unknown] {
  let have: string, want: string;
  try {
    have = arg(ctx, specs, "approver-role", tString);
    const as = findSpec(specs, "ApproverSpec");
    want = as instanceof ApproverSpec ? as.role : arg(ctx, specs, "role", tString);
  } catch (e) {
    return [-1, e];
  }
  if (have === "" || have !== want) return [-1, null];
  return [1, null];
}

/**
 * IsAboveLevel is a rule: +1 when approver-level is at or above the minimum
 * level, -1 otherwise. The minimum is the level of a typed ApproverSpec when
 * one is attached (타입 Spec ApproverSpec로도 받는다), else the level input.
 * A missing or mistyped input is -1 with the input error as evidence.
 */
export function IsAboveLevel(ctx: Context, specs: Specs): [number, unknown] {
  let have: number, minLevel: number;
  try {
    have = numArg(ctx, specs, "approver-level");
    const as = findSpec(specs, "ApproverSpec");
    minLevel = as instanceof ApproverSpec ? as.level : numArg(ctx, specs, "level");
  } catch (e) {
    return [-1, e];
  }
  if (have < minLevel) return [-1, null];
  return [1, null];
}

/**
 * IsBudgetFrozen is a rule: +1 when budget is frozen, -1 otherwise. A
 * missing, mistyped or null budget is -1 with an error as evidence.
 */
export function IsBudgetFrozen(ctx: Context, specs: Specs): [number, unknown] {
  let frozen: boolean;
  try {
    frozen = arg(ctx, specs, "budget", tBudget).frozen;
  } catch (e) {
    return [-1, e];
  }
  if (!frozen) return [-1, null];
  return [1, null];
}

/**
 * IsCEOOverride is a rule: +1 when approver-role is "ceo", -1 otherwise. A
 * missing or mistyped input is -1 with the input error as evidence.
 */
export function IsCEOOverride(ctx: Context, specs: Specs): [number, unknown] {
  let role: string;
  try {
    role = arg(ctx, specs, "approver-role", tString);
  } catch (e) {
    return [-1, e];
  }
  if (role !== "ceo") return [-1, null];
  return [1, null];
}

/**
 * IsDirectManager is a rule: +1 when org-tree reports approver-id as the
 * direct manager of requester-id, -1 otherwise. A missing, mistyped or null
 * input is -1 with an error as evidence.
 */
export function IsDirectManager(ctx: Context, specs: Specs): [number, unknown] {
  let direct: boolean;
  try {
    const tree = arg(ctx, specs, "org-tree", tOrgTree);
    const approverID = arg(ctx, specs, "approver-id", tString);
    const requesterID = arg(ctx, specs, "requester-id", tString);
    direct = tree.isDirectManager(approverID, requesterID);
  } catch (e) {
    return [-1, e];
  }
  if (!direct) return [-1, null];
  return [1, null];
}

/**
 * IsSmallAmount is a rule: +1 when amount is at or below the threshold, -1
 * otherwise. The threshold is the max of a typed ThresholdSpec when one is
 * attached (타입 Spec ThresholdSpec로도 받는다), else the max input. A
 * missing or mistyped input is -1 with the input error as evidence.
 */
export function IsSmallAmount(ctx: Context, specs: Specs): [number, unknown] {
  let amount: number, limit: number;
  try {
    amount = numArg(ctx, specs, "amount");
    const ts = findSpec(specs, "ThresholdSpec");
    limit = ts instanceof ThresholdSpec ? ts.max : numArg(ctx, specs, "max");
  } catch (e) {
    return [-1, e];
  }
  if (amount > limit) return [-1, null];
  return [1, null];
}

/**
 * IsUnderBudget is a rule: +1 when amount is at or below the budget's
 * remaining, -1 otherwise. A missing, mistyped or null input is -1 with an
 * error as evidence.
 */
export function IsUnderBudget(ctx: Context, specs: Specs): [number, unknown] {
  let amount: number, remaining: number;
  try {
    amount = numArg(ctx, specs, "amount");
    remaining = arg(ctx, specs, "budget", tBudget).remaining;
  } catch (e) {
    return [-1, e];
  }
  if (amount > remaining) return [-1, null];
  return [1, null];
}

/**
 * IsUrgent is a rule: +1 when request-metadata["urgent"] is true, -1
 * otherwise (no key or a non-boolean value count as not urgent). A missing,
 * null or mistyped input is -1 with the input error as evidence.
 */
export function IsUrgent(ctx: Context, specs: Specs): [number, unknown] {
  let meta: Record<string, unknown>;
  try {
    meta = arg(ctx, specs, "request-metadata", tMap);
  } catch (e) {
    return [-1, e];
  }
  if (meta.urgent !== true) return [-1, null];
  return [1, null];
}

const rule = FuncKind.Rule;

/**
 * Funcs lists the functions TANGO documents may call from this package.
 * role and level are also taken from a typed ApproverSpec, max from a typed
 * ThresholdSpec, when one is attached.
 */
export const Funcs: Registry = {
  HasApprovalRole: { fn: HasApprovalRole, kind: rule, usage: `
in:
  approver-role: string
  role: string
` },
  IsAboveLevel: { fn: IsAboveLevel, kind: rule, usage: `
in:
  approver-level: int64
  level: int64
` },
  IsBudgetFrozen: { fn: IsBudgetFrozen, kind: rule, usage: `
in:
  budget: "*Budget"
` },
  IsCEOOverride: { fn: IsCEOOverride, kind: rule, usage: `
in:
  approver-role: string
` },
  IsDirectManager: { fn: IsDirectManager, kind: rule, usage: `
in:
  org-tree: OrgTree
  approver-id: string
  requester-id: string
` },
  IsSmallAmount: { fn: IsSmallAmount, kind: rule, usage: `
in:
  amount: float64
  max: float64
` },
  IsUnderBudget: { fn: IsUnderBudget, kind: rule, usage: `
in:
  amount: float64
  budget: "*Budget"
` },
  IsUrgent: { fn: IsUrgent, kind: rule, usage: `
in:
  request-metadata: map[string]any
` },
};
