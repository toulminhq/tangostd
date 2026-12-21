import type { Spec } from "tangine";

/** ExpirySpec carries the expiry time for expiration checks. */
export class ExpirySpec implements Spec {
  expiresAt: Date;
  constructor(expiresAt: Date = new Date(0)) { this.expiresAt = expiresAt; }
  /** specName returns the type identifier for ExpirySpec. */
  specName(): string { return "ExpirySpec"; }
  /** validate never throws — ExpirySpec validation is context-dependent. */
  validate(): void {}
}

/** OwnerSpec is a data-only spec for ownership checks. */
export class OwnerSpec implements Spec {
  /** specName returns the type identifier for OwnerSpec. */
  specName(): string { return "OwnerSpec"; }
  /** validate never throws — OwnerSpec has no required fields. */
  validate(): void {}
}
