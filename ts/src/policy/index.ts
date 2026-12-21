import { FuncKind, type Registry } from "tangine";
import { HasHeader, IsAuthenticated, IsIPInList, IsInRole, IsOwner, IsRateLimited } from "./rules.js";

export { HasHeader, IsAuthenticated, IsIPInList, IsInRole, IsOwner, IsRateLimited } from "./rules.js";
export { HeaderSpec, IPListSpec, OwnerSpec, RoleSpec } from "./specs.js";
export type { RateLimiter } from "./helpers.js";

/** Funcs lists the functions TANGDOWN documents may call from this package. */
export const Funcs: Registry = {
  HasHeader: { fn: HasHeader, kind: FuncKind.Rule, usage: `
in:
  header: string
  headers: map[string]string
` },
  IsAuthenticated: { fn: IsAuthenticated, kind: FuncKind.Rule, usage: `
in:
  user: any
` },
  IsIPInList: { fn: IsIPInList, kind: FuncKind.Rule, usage: `
in:
  list: "[]string"
  client-ip: string
` },
  IsInRole: { fn: IsInRole, kind: FuncKind.Rule, usage: `
in:
  user: any
  user-role: any
  role: any
` },
  IsOwner: { fn: IsOwner, kind: FuncKind.Rule, usage: `
in:
  user: any
  user-id: any
  resource-owner: any
` },
  IsRateLimited: { fn: IsRateLimited, kind: FuncKind.Rule, usage: `
in:
  rate-limiter: RateLimiter
  client-ip: string
` },
};
