import type { TypeCheck } from "tangine";
import { isPlainObject } from "../internal/check.js";

/** Budget represents budget status. */
export interface Budget {
  remaining: number;
  frozen: boolean;
}

/** OrgTree abstracts organizational hierarchy queries. */
export interface OrgTree {
  isDirectManager(approverID: string, requesterID: string): boolean;
  level(userID: string): number;
}

/** tBudget accepts an object with a numeric remaining and boolean frozen (Go *Budget). */
export const tBudget: TypeCheck<Budget> = {
  name: "*Budget",
  is: (v): v is Budget => isPlainObject(v) && typeof v.remaining === "number" && typeof v.frozen === "boolean",
};

/** tOrgTree accepts an object with isDirectManager and level methods (Go OrgTree). */
export const tOrgTree: TypeCheck<OrgTree> = {
  name: "OrgTree",
  is: (v): v is OrgTree => typeof v === "object" && v !== null
    && typeof (v as OrgTree).isDirectManager === "function" && typeof (v as OrgTree).level === "function",
};
