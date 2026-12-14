import { minimum } from "../internal/verdict.js";
import { newContext, type Context, type Graph, type TraceEntry } from "toulmin";

/** UserContext holds the per-request facts a feature graph is evaluated against. */
export interface UserContext {
  user?: unknown;
  id?: string;
  region?: string;
  attributes?: Record<string, unknown> | null;
}

/** FeatureResult is the outcome of evaluating one feature, with its trace. */
export interface FeatureResult {
  name: string;
  enabled: boolean;
  verdict: number;
  trace: TraceEntry[];
}

/**
 * buildFeatureContext puts the feature name and the UserContext fields into
 * a toulmin Context: featureName, user, id, region, attributes. Absent fields
 * are stored as their zero value (null, "").
 */
export function buildFeatureContext(name: string, uc: UserContext): Context {
  const ctx = newContext();
  ctx.set("featureName", name);
  ctx.set("user", uc.user ?? null);
  ctx.set("id", uc.id ?? "");
  ctx.set("region", uc.region ?? "");
  ctx.set("attributes", uc.attributes ?? null);
  return ctx;
}

/** Flags holds feature graphs by name, in registration order. */
export class Flags {
  private features = new Map<string, Graph>();
  private order: string[] = [];

  /** register adds or replaces the graph for name; a new name goes to the end of the order. */
  register(name: string, g: Graph): void {
    if (!this.features.has(name)) this.order.push(name);
    this.features.set(name, g);
  }

  private graph(name: string): Graph {
    const g = this.features.get(name);
    if (!g) throw new Error(`feature not registered: ${name}`);
    return g;
  }

  /**
   * isEnabled evaluates the feature for uc: true when the minimum active
   * verdict is above 0; false when the graph yields no result. Throws when the
   * feature is not registered or evaluation fails.
   */
  isEnabled(name: string, uc: UserContext): boolean {
    const results = this.graph(name).evaluate(buildFeatureContext(name, uc));
    if (results.length === 0) return false;
    return minimum(results).verdict > 0;
  }

  /**
   * evaluateTrace is isEnabled with the verdict and trace. A graph with no
   * result is disabled with verdict -1. Throws like isEnabled.
   */
  evaluateTrace(name: string, uc: UserContext): FeatureResult {
    const results = this.graph(name).evaluate(buildFeatureContext(name, uc), { trace: true });
    if (results.length === 0) return { name, enabled: false, verdict: -1, trace: [] };
    const { verdict, trace } = minimum(results);
    return { name, enabled: verdict > 0, verdict, trace };
  }

  /** list returns the enabled feature names in registration order. Throws on the first failure. */
  list(uc: UserContext): string[] {
    return this.order.filter((name) => this.isEnabled(name, uc));
  }
}

/** newFlags returns an empty Flags. */
export function newFlags(): Flags {
  return new Flags();
}
