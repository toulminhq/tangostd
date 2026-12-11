import { arg, findSpec, FuncKind, type Context, type Registry, type Specs } from "toulmin";
import { tTime } from "../internal/check.js";
import { scalarArg } from "./scalar-arg.js";
import { ExpirySpec } from "./specs.js";

export { ExpirySpec, OwnerSpec } from "./specs.js";
export { Machine, newMachine, type TransitionRequest, type TransitionContext, type TraceResult } from "./machine.js";

/**
 * IsCurrentState is a rule: +1 when current-state equals from (the
 * transition request's source state) by value, -1 otherwise. States may be
 * strings or numbers compared like IsOwner's IDs (2 = "2"). Both inputs are
 * required: a missing input, or one that is not a string or number, gives -1
 * with the input error as evidence; a null or empty state gives -1, evidence null.
 */
export function IsCurrentState(ctx: Context, specs: Specs): [number, unknown] {
  let from: string, current: string;
  try {
    from = scalarArg(ctx, specs, "from");
    current = scalarArg(ctx, specs, "current-state");
  } catch (e) {
    return [-1, e];
  }
  if (current === "" || current !== from) return [-1, null];
  return [1, null];
}

/**
 * IsExpired is a rule: +1 when the current time is after expires-at, -1
 * otherwise. expires-at is also accepted as the typed Spec ExpirySpec (TANGO
 * criterion clause or .with), looked up by name among specs; it wins over
 * input expires-at. Without an ExpirySpec, expires-at is required: a missing
 * or mistyped input gives -1 with the input error as evidence.
 */
export function IsExpired(ctx: Context, specs: Specs): [number, unknown] {
  let expiresAt: Date;
  const es = findSpec(specs, "ExpirySpec");
  if (es instanceof ExpirySpec) {
    expiresAt = es.expiresAt;
  } else {
    try {
      expiresAt = arg(ctx, specs, "expires-at", tTime);
    } catch (e) {
      return [-1, e];
    }
  }
  if (!(Date.now() > expiresAt.getTime())) return [-1, null];
  return [1, null];
}

/**
 * IsOwner is a rule: +1 when user-id equals resource-owner-id by value, -1
 * otherwise. Each ID may be a string or number: 5 and "5" are equal; "05" or
 * "5.0" is not 5 (see scalarForm). Both inputs are required: a missing input,
 * or one that is not a string or number, gives -1 with the input error as
 * evidence; a null or empty ID gives -1, evidence null. OwnerSpec carries no
 * criterion, so it is accepted but not read.
 */
export function IsOwner(ctx: Context, specs: Specs): [number, unknown] {
  let userID: string, owner: string;
  try {
    userID = scalarArg(ctx, specs, "user-id");
    owner = scalarArg(ctx, specs, "resource-owner-id");
  } catch (e) {
    return [-1, e];
  }
  if (userID === "" || userID !== owner) return [-1, null];
  return [1, null];
}

const rule = FuncKind.Rule;

/**
 * Funcs lists the functions TANGO documents may call from this package.
 * The criterion input expires-at is also accepted as the typed Spec
 * ExpirySpec (see IsExpired). The states and IDs compared by IsCurrentState
 * and IsOwner are any: a string or number, equal by value (5 = "5").
 */
export const Funcs: Registry = {
  IsCurrentState: { fn: IsCurrentState, kind: rule, usage: `
in:
  from: any
  current-state: any
` },
  IsExpired: { fn: IsExpired, kind: rule, usage: `
in:
  expires-at: time.Time
` },
  IsOwner: { fn: IsOwner, kind: rule, usage: `
in:
  user-id: any
  resource-owner-id: any
` },
};
