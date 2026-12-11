import type { Spec } from "toulmin";

/** ApproverSpec carries criteria for approver checks. */
export class ApproverSpec implements Spec {
  /** role to match (for HasApprovalRole) */
  role: string;
  /** minimum level (for IsAboveLevel) */
  level: number;

  constructor(init: { role?: string; level?: number } = {}) {
    this.role = init.role ?? "";
    this.level = init.level ?? 0;
  }

  /** specName returns the type identifier for ApproverSpec. */
  specName(): string { return "ApproverSpec"; }

  /** validate never throws: ApproverSpec has no invalid field values. */
  validate(): void {}
}

/** ThresholdSpec specifies an amount threshold. */
export class ThresholdSpec implements Spec {
  max: number;

  constructor(max = 0) { this.max = max; }

  /** specName returns the type identifier. */
  specName(): string { return "ThresholdSpec"; }

  /** validate checks that max is positive. Throws on failure. */
  validate(): void {
    if (!(this.max > 0)) throw new Error("ThresholdSpec: max must be positive");
  }
}
