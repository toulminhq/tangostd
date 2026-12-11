import type { Spec } from "toulmin";

/** HeaderSpec names the request header HasHeader looks for. */
export class HeaderSpec implements Spec {
  header: string;
  constructor(s: { header?: string } = {}) { this.header = s.header ?? ""; }
  specName(): string { return "HeaderSpec"; }
  /** Throws when header is empty. */
  validate(): void {
    if (this.header === "") throw new Error("HeaderSpec: header is required");
  }
}

/** IPListSpec carries a named IP list (block list, allow list, ...) for IsIPInList. */
export class IPListSpec implements Spec {
  purpose: string;
  list: string[];
  constructor(s: { purpose?: string; list?: string[] } = {}) {
    this.purpose = s.purpose ?? "";
    this.list = s.list ?? [];
  }
  specName(): string { return "IPListSpec"; }
  /** Throws when purpose is empty. */
  validate(): void {
    if (this.purpose === "") throw new Error("IPListSpec: Purpose is required");
  }
}

/** OwnerSpec marks an ownership check; it has no fields. */
export class OwnerSpec implements Spec {
  specName(): string { return "OwnerSpec"; }
  /** Never fails. */
  validate(): void {}
}

/** RoleSpec carries the role IsInRole requires. */
export class RoleSpec implements Spec {
  role: string;
  constructor(s: { role?: string } = {}) { this.role = s.role ?? ""; }
  specName(): string { return "RoleSpec"; }
  /** Throws when role is empty. */
  validate(): void {
    if (this.role === "") throw new Error("RoleSpec: Role is required");
  }
}
