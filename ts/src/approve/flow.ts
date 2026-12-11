import { newContext, type Context, type Graph, type TraceEntry } from "toulmin";
import type { Budget, OrgTree } from "./types.js";

/** ApprovalRequest represents an approval request. */
export interface ApprovalRequest {
  amount?: number;
  category?: string;
  requesterID?: string;
  description?: string;
  metadata?: Record<string, unknown> | null;
}

/** ApprovalContext holds per-step facts for approval evaluation. */
export interface ApprovalContext {
  approver?: unknown;
  approverID?: string;
  approverRole?: string;
  approverLevel?: number;
  budget?: Budget | null;
  orgTree?: OrgTree | null;
  metadata?: Record<string, unknown> | null;
}

/** Step holds a single approval step. */
export interface Step {
  name: string;
  graph: Graph;
}

/** StepResult holds the result of a single approval step. */
export interface StepResult {
  name: string;
  verdict: number;
  trace: TraceEntry[];
}

/** FlowResult holds the result of a multi-step approval flow. */
export interface FlowResult {
  approved: boolean;
  steps: StepResult[];
}

/** StepContextFunc returns an ApprovalContext for the given step name. */
export type StepContextFunc = (stepName: string) => ApprovalContext | null;

/** buildApproveContext converts an ApprovalRequest and ApprovalContext into a toulmin Context. */
export function buildApproveContext(req: ApprovalRequest, ac: ApprovalContext | null): Context {
  const a = ac ?? {};
  const ctx = newContext();
  ctx.set("amount", req.amount ?? 0);
  ctx.set("category", req.category ?? "");
  ctx.set("requesterID", req.requesterID ?? "");
  ctx.set("description", req.description ?? "");
  ctx.set("requestMetadata", req.metadata ?? null);
  ctx.set("approver", a.approver ?? null);
  ctx.set("approverID", a.approverID ?? "");
  ctx.set("approverRole", a.approverRole ?? "");
  ctx.set("approverLevel", a.approverLevel ?? 0);
  ctx.set("budget", a.budget ?? null);
  ctx.set("orgTree", a.orgTree ?? null);
  ctx.set("metadata", a.metadata ?? null);
  return ctx;
}

/** Flow manages a multi-step approval workflow. */
export class Flow {
  readonly name: string;
  readonly steps: Step[] = [];

  constructor(name: string) { this.name = name; }

  /** addStep registers an approval step and returns the flow for chaining. */
  addStep(name: string, g: Graph): Flow {
    this.steps.push({ name, graph: g });
    return this;
  }

  /**
   * evaluate runs all steps sequentially. All steps must pass (verdict > 0).
   * Stops at the first failing step. Throws on a graph error.
   */
  evaluate(req: ApprovalRequest, ctxBuilder: StepContextFunc): FlowResult {
    const result: FlowResult = { approved: true, steps: [] };
    for (const step of this.steps) {
      const ctx = buildApproveContext(req, ctxBuilder(step.name));
      const results = step.graph.evaluate(ctx, { trace: true });
      let verdict = -1;
      let trace: TraceEntry[] = [];
      if (results.length > 0) {
        verdict = results[0].verdict;
        trace = results[0].trace ?? [];
      }
      result.steps.push({ name: step.name, verdict, trace });
      if (verdict <= 0) {
        result.approved = false;
        return result;
      }
    }
    return result;
  }
}

/** newFlow creates an empty Flow. */
export function newFlow(name: string): Flow {
  return new Flow(name);
}
