import { minimum } from "../internal/verdict.js";
import { newContext, type Context, type Graph, type TraceEntry } from "toulmin";

/** TransitionRequest represents a state transition request. */
export interface TransitionRequest {
  from: string;
  to: string;
  event: string;
}

/** TransitionContext holds per-request facts for transition evaluation. */
export interface TransitionContext {
  currentState: string;
  user?: unknown;
  resource?: unknown;
  metadata?: Record<string, unknown> | null;
  userID?: string;
  resourceOwnerID?: string;
}

/** TraceResult holds the transition evaluation result with trace. */
export interface TraceResult {
  verdict: number;
  from: string;
  to: string;
  event: string;
  trace: TraceEntry[];
}

/** transition holds a registered transition's metadata. */
interface Transition {
  from: string;
  event: string;
  to: string;
  graph: Graph;
}

/** buildStateContext converts a TransitionRequest and TransitionContext into a toulmin Context. */
export function buildStateContext(req: TransitionRequest, tc: TransitionContext): Context {
  const ctx = newContext();
  ctx.set("from", req.from);
  ctx.set("to", req.to);
  ctx.set("event", req.event);
  ctx.set("currentState", tc.currentState);
  ctx.set("user", tc.user ?? null);
  ctx.set("resource", tc.resource ?? null);
  ctx.set("metadata", tc.metadata ?? null);
  ctx.set("userID", tc.userID ?? "");
  ctx.set("resourceOwnerID", tc.resourceOwnerID ?? "");
  return ctx;
}

/** Machine manages state transition graphs. */
export class Machine {
  /** key: "from:event" */
  readonly transitions = new Map<string, Transition>();
  /** insertion order for mermaid */
  readonly order: string[] = [];

  /** add registers a transition graph. */
  add(from: string, event: string, to: string, g: Graph): void {
    const key = from + ":" + event;
    this.transitions.set(key, { from, event, to, graph: g });
    this.order.push(key);
  }

  private lookup(req: TransitionRequest): Transition {
    const t = this.transitions.get(req.from + ":" + req.event);
    if (!t) throw new Error(`no transition registered for ${req.from}:${req.event}`);
    return t;
  }

  /** can evaluates whether the transition is allowed and returns the verdict. Throws on an unregistered transition or a graph error. */
  can(req: TransitionRequest, tctx: TransitionContext): number {
    const t = this.lookup(req);
    const results = t.graph.evaluate(buildStateContext(req, tctx));
    if (results.length === 0) return -1;
    return minimum(results).verdict;
  }

  /** canTrace evaluates the transition with full trace. Throws like can. */
  canTrace(req: TransitionRequest, tctx: TransitionContext): TraceResult {
    const t = this.lookup(req);
    const results = t.graph.evaluate(buildStateContext(req, tctx), { trace: true });
    if (results.length === 0) return { verdict: -1, from: t.from, to: t.to, event: t.event, trace: [] };
    return { ...minimum(results), from: t.from, to: t.to, event: t.event };
  }

  /** mermaid returns a Mermaid stateDiagram-v2 string from registered transitions. */
  mermaid(): string {
    let b = "stateDiagram-v2\n";
    for (const key of this.order) {
      const t = this.transitions.get(key)!;
      b += `    ${t.from} --> ${t.to} : ${t.event}\n`;
    }
    return b;
  }
}

/** newMachine creates an empty Machine. */
export function newMachine(): Machine {
  return new Machine();
}
