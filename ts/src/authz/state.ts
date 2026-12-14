import type { RuleFunc } from "toulmin";
import type { OwnershipMapping } from "./ownership-mapping.js";

/** Host policy and ownership metadata registered by init. */
export const state: {
  policy: RuleFunc | null;
  ownerships: OwnershipMapping[] | null;
} = {
  policy: null,
  ownerships: null,
};
