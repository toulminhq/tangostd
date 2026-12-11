/** OwnershipMapping represents a resource-to-table ownership mapping from @ownership annotations. */
export interface OwnershipMapping {
  /** "gig", "proposal" */
  resource: string;
  /** "gigs", "proposals" */
  table: string;
  /** "client_id", "freelancer_id" */
  column: string;
}
