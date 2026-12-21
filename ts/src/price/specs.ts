import type { Spec } from "tangine";
import { formatFloat } from "../internal/go-fmt.js";

/**
 * DiscountSpec carries discount criteria.
 * rate and fixed can be combined. min/max constrain the result.
 */
export class DiscountSpec implements Spec {
  /** discount name ("SAVE30", "basic", "blackfriday") */
  name: string;
  /** percentage discount (0.3 = 30%). 0 = not applied */
  rate: number;
  /** fixed amount discount (5000). 0 = not applied */
  fixed: number;
  /** minimum discount guarantee. 0 = no minimum */
  min: number;
  /** maximum discount cap. 0 = no cap */
  max: number;

  constructor(init: { name?: string; rate?: number; fixed?: number; min?: number; max?: number } = {}) {
    this.name = init.name ?? "";
    this.rate = init.rate ?? 0;
    this.fixed = init.fixed ?? 0;
    this.min = init.min ?? 0;
    this.max = init.max ?? 0;
  }

  /** specName returns the type identifier for DiscountSpec. */
  specName(): string { return "DiscountSpec"; }

  /** validate checks that DiscountSpec fields are valid. Throws on failure. */
  validate(): void {
    if (![this.rate, this.fixed, this.min, this.max].every(Number.isFinite)) throw new Error("price: non-finite discount field");
    if (this.rate < 0 || this.rate > 1) {
      throw new Error(`DiscountSpec: Rate must be between 0 and 1, got ${this.rate.toFixed(6)}`);
    }
    if (this.fixed < 0) {
      throw new Error(`DiscountSpec: Fixed must be non-negative, got ${this.fixed.toFixed(6)}`);
    }
  }
}

/** MemberSpec carries membership criteria. */
export class MemberSpec implements Spec {
  /** membership level to match ("basic", "gold", "vip") */
  level: string;
  /** discount to apply if matched */
  discount: DiscountSpec | null;

  constructor(init: { level?: string; discount?: DiscountSpec | null } = {}) {
    this.level = init.level ?? "";
    this.discount = init.discount ?? null;
  }

  /** specName returns the type identifier for MemberSpec. */
  specName(): string { return "MemberSpec"; }

  /** validate checks that MemberSpec fields are valid. Throws on failure. */
  validate(): void {
    if (this.level === "") throw new Error("MemberSpec: Level must not be empty");
  }
}

/** BulkOrderSpec carries minimum quantity criteria for bulk order checks. */
export class BulkOrderSpec implements Spec {
  /** minimum quantity for bulk order */
  minQuantity: number;

  constructor(minQuantity = 0) { this.minQuantity = minQuantity; }

  /** specName returns the type identifier for BulkOrderSpec. */
  specName(): string { return "BulkOrderSpec"; }

  /** validate checks that BulkOrderSpec fields are valid. Throws on failure. */
  validate(): void {
    if (!(this.minQuantity > 0)) {
      throw new Error(`BulkOrderSpec: MinQuantity must be positive, got ${formatFloat(this.minQuantity)}`);
    }
  }
}
