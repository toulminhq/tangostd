import { FuncKind, type Registry } from "toulmin";
import { HasAttribute, IsBetaUser, IsInternalStaff, IsLegacyBrowser, IsRegion, IsUserInPercentage } from "./rules.js";

export { HasAttribute, IsBetaUser, IsInternalStaff, IsLegacyBrowser, IsRegion, IsUserInPercentage } from "./rules.js";
export { AttributeSpec, PercentageSpec, RegionSpec } from "./specs.js";
export { Flags, newFlags, type FeatureResult, type UserContext } from "./flags.js";

/**
 * Funcs lists the functions TANGO documents may call from this package.
 * Criteria inputs (region, key/value, percentage) may also arrive as the typed
 * Specs RegionSpec, AttributeSpec and PercentageSpec.
 */
export const Funcs: Registry = {
  IsBetaUser: { fn: IsBetaUser, kind: FuncKind.Rule, usage: `
in:
  beta: bool
` },
  IsInternalStaff: { fn: IsInternalStaff, kind: FuncKind.Rule, usage: `
in:
  internal: bool
` },
  IsRegion: { fn: IsRegion, kind: FuncKind.Rule, usage: `
in:
  user-region: string
  region: string
` },
  HasAttribute: { fn: HasAttribute, kind: FuncKind.Rule, usage: `
in:
  attributes: map[string]any
  key: string
  value: any
` },
  IsLegacyBrowser: { fn: IsLegacyBrowser, kind: FuncKind.Rule, usage: `
in:
  legacy-browser: bool
` },
  IsUserInPercentage: { fn: IsUserInPercentage, kind: FuncKind.Rule, usage: `
in:
  user-id: string
  percentage: float64
` },
};
