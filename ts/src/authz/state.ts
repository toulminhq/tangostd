import type { OwnershipMapping } from "./ownership-mapping.js";

/**
 * state is the global authz state set by init (Go: globalPolicy and
 * globalOwnerships). Not re-exported from index.ts.
 *
 * policy holds the loaded OPA policy text. Check, its only reader in Go, is
 * not ported, so nothing in this port reads it yet.
 */
export const state: {
  policy: string;
  ownerships: OwnershipMapping[] | null;
} = {
  policy: "",
  ownerships: null,
};
