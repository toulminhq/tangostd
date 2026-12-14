import { minimum } from "../internal/verdict.js";
import type { Graph } from "toulmin";
import { buildModerateContext } from "./helpers.js";
import { ActionAllow, ActionBlock, ActionFlag, type Content, type ContentContext, type ReviewResult } from "./types.js";

/** Moderator evaluates content against a toulmin moderation graph. */
export class Moderator {
  private graph: Graph;
  constructor(g: Graph) { this.graph = g; }

  /**
   * review evaluates content in cc and maps the minimum active verdict to an action:
   * above 0.3 allow, above 0 flag, otherwise block. A graph with no result
   * blocks with verdict -1. Throws when evaluation fails.
   */
  review(content: Content, cc: ContentContext): ReviewResult {
    const results = this.graph.evaluate(buildModerateContext(content, cc), { trace: true });
    if (results.length === 0) return { allowed: false, verdict: -1, action: ActionBlock, trace: [] };
    const { verdict: v, trace } = minimum(results);
    if (v > 0.3) return { allowed: true, verdict: v, action: ActionAllow, trace };
    if (v > 0) return { allowed: false, verdict: v, action: ActionFlag, trace };
    return { allowed: false, verdict: v, action: ActionBlock, trace };
  }
}

/** newModerator returns a Moderator for g. */
export function newModerator(g: Graph): Moderator {
  return new Moderator(g);
}
