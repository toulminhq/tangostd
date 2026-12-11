import { arg, optArg, specsGet, type Context, type Specs } from "toulmin";
import { tBool, tMap, tString } from "../internal/check.js";
import { argNum, hashPercentage, sameAttr, specOf } from "./helpers.js";
import { AttributeSpec, PercentageSpec, RegionSpec } from "./specs.js";

/** optFlag is the shared body of the optional-bool rules. */
function optFlag(ctx: Context, specs: Specs, name: string): [number, unknown] {
  let on: boolean | null;
  try {
    on = optArg(ctx, specs, name, tBool);
  } catch (e) {
    return [-1, e];
  }
  return on === true ? [1, null] : [-1, null];
}

/**
 * IsBetaUser is a rule: +1 when the input beta is true, -1 otherwise. beta is
 * optional (missing counts as false, evidence null); a non-bool value is -1
 * with the input error as evidence.
 */
export function IsBetaUser(ctx: Context, specs: Specs): [number, unknown] {
  return optFlag(ctx, specs, "beta");
}

/**
 * IsInternalStaff is a rule: +1 when the input internal is true, -1
 * otherwise. internal is optional (missing counts as false, evidence null); a
 * non-bool value is -1 with the input error as evidence.
 */
export function IsInternalStaff(ctx: Context, specs: Specs): [number, unknown] {
  return optFlag(ctx, specs, "internal");
}

/**
 * IsLegacyBrowser is a rule: +1 when the input legacy-browser is true, -1
 * otherwise. legacy-browser is optional (missing counts as false, evidence
 * null); a non-bool value is -1 with the input error as evidence.
 */
export function IsLegacyBrowser(ctx: Context, specs: Specs): [number, unknown] {
  return optFlag(ctx, specs, "legacy-browser");
}

/**
 * IsRegion is a rule: +1 when the input user-region equals the region, -1
 * otherwise. The region comes from a RegionSpec anywhere in specs; without
 * one it is the input region. A missing or non-string input is -1 with the
 * input error as evidence.
 */
export function IsRegion(ctx: Context, specs: Specs): [number, unknown] {
  let userRegion: string;
  let region: string;
  try {
    userRegion = arg(ctx, specs, "user-region", tString);
    const rs = specOf(specs, RegionSpec);
    region = rs ? rs.region : arg(ctx, specs, "region", tString);
  } catch (e) {
    return [-1, e];
  }
  return userRegion === region ? [1, null] : [-1, null];
}

/**
 * HasAttribute is a rule: +1 when the input attributes holds key with a value
 * equal to value (same type and ===; arrays and objects never match), -1
 * otherwise. key and value come from an AttributeSpec anywhere in specs;
 * without one they are the inputs key and value (value may be null but must
 * be given). A missing or mistyped input is -1 with the error as evidence.
 */
export function HasAttribute(ctx: Context, specs: Specs): [number, unknown] {
  let attrs: Record<string, unknown>;
  let key: string;
  let value: unknown;
  try {
    attrs = arg(ctx, specs, "attributes", tMap);
    const as = specOf(specs, AttributeSpec);
    if (as) {
      key = as.key;
      value = as.value;
    } else {
      key = arg(ctx, specs, "key", tString);
      const [v, given] = specsGet(specs, ctx, "value");
      if (!given) throw new Error(`feature: missing input ${JSON.stringify("value")}`);
      value = v;
    }
  } catch (e) {
    return [-1, e];
  }
  if (!Object.hasOwn(attrs, key) || !sameAttr(attrs[key], value)) return [-1, null];
  return [1, null];
}

/**
 * IsUserInPercentage is a rule: +1 when the input user-id hashes below the
 * rollout percentage, -1 otherwise. The percentage comes from a
 * PercentageSpec anywhere in specs; without one it is the input percentage
 * (any finite number). A missing or mistyped input is -1 with the error as
 * evidence.
 */
export function IsUserInPercentage(ctx: Context, specs: Specs): [number, unknown] {
  let id: string;
  let pct: number;
  try {
    id = arg(ctx, specs, "user-id", tString);
    const ps = specOf(specs, PercentageSpec);
    pct = ps ? ps.percentage : argNum(ctx, specs, "percentage");
  } catch (e) {
    return [-1, e];
  }
  return hashPercentage(id) >= pct ? [-1, null] : [1, null];
}
