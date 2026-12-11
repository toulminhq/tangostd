import type { Spec } from "toulmin";

/** AttributeSpec carries the attribute key and the value HasAttribute matches. */
export class AttributeSpec implements Spec {
  key: string;
  value: unknown;
  constructor(s: { key?: string; value?: unknown } = {}) {
    this.key = s.key ?? "";
    this.value = s.value ?? null;
  }
  specName(): string { return "AttributeSpec"; }
  /** Throws when key is empty. */
  validate(): void {
    if (this.key === "") throw new Error("AttributeSpec: Key must not be empty");
  }
}

/** PercentageSpec carries the rollout percentage (0.0 ~ 1.0) for IsUserInPercentage. */
export class PercentageSpec implements Spec {
  percentage: number;
  constructor(s: { percentage?: number } = {}) { this.percentage = s.percentage ?? 0; }
  specName(): string { return "PercentageSpec"; }
  /** Throws when percentage is outside [0, 1]. */
  validate(): void {
    if (this.percentage < 0 || this.percentage > 1) {
      throw new Error(`PercentageSpec: Percentage must be between 0 and 1, got ${this.percentage.toFixed(6)}`);
    }
  }
}

/** RegionSpec carries the target region code ("KR", "US", ...) for IsRegion. */
export class RegionSpec implements Spec {
  region: string;
  constructor(s: { region?: string } = {}) { this.region = s.region ?? ""; }
  specName(): string { return "RegionSpec"; }
  /** Throws when region is empty. */
  validate(): void {
    if (this.region === "") throw new Error("RegionSpec: Region must not be empty");
  }
}
