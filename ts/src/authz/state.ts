import type { OwnershipMapping } from "./ownership-mapping.js";

/**
 * state is the global authz state set by init (Go: globalPolicy and
 * globalOwnerships). Not re-exported from index.ts.
 *
 * policy holds the text read at initialization.
 */
export const state: {
  path: string;
  policy: string;
  ownerships: OwnershipMapping[] | null;
} = {
  path: "",
  policy: "",
  ownerships: null,
};
