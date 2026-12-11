import { describe, it, expect } from "vitest";
import { Graph, InSpec, type Context, type Specs } from "toulmin";
import { IsCurrentState, IsExpired, ExpirySpec, Machine, newMachine, type TransitionRequest } from "../../src/state/index.js";
import { buildStateContext } from "../../src/state/machine.js";

function isAdmin(_ctx: Context, _specs: Specs): [number, unknown] { return [1, null]; }
function isAuth(_ctx: Context, _specs: Specs): [number, unknown] { return [1, null]; }

const req: TransitionRequest = { from: "pending", to: "accepted", event: "accept" };
const fromSpec = new InSpec({ name: "from", path: ["from"] });
const currentSpec = new InSpec({ name: "current-state", path: ["currentState"] });

function currentGraph(): Graph {
  const g = new Graph("proposal:accept");
  g.rule(IsCurrentState).with(fromSpec).with(currentSpec);
  return g;
}

function cycleGraph(): Graph {
  const g = new Graph("proposal:accept");
  const a = g.rule(function cycleA(): [number, unknown] { return [1, null]; });
  const b = g.counter(function cycleB(): [number, unknown] { return [1, null]; });
  b.attacks(a);
  a.attacks(b);
  return g;
}

describe("state machine", () => {
  it("newMachine", () => {
    const m = newMachine();
    expect(m).toBeInstanceOf(Machine);
    expect(m.transitions.size).toBe(0);
  });

  it("add", () => {
    const m = newMachine();
    const g = new Graph("test:add");
    m.add("pending", "accept", "accepted", g);
    const tr = m.transitions.get("pending:accept");
    expect(tr).toEqual({ from: "pending", event: "accept", to: "accepted", graph: g });
    expect(tr!.graph).toBe(g);
    expect(m.order).toEqual(["pending:accept"]);
    m.add("pending", "reject", "rejected", new Graph("test:add2"));
    expect(m.order).toEqual(["pending:accept", "pending:reject"]);
  });

  it("buildStateContext", () => {
    const r = { from: "draft", to: "published", event: "publish" };
    const tc = { currentState: "draft", user: "alice", resource: "doc-1", metadata: { k: "v" }, userID: "u-1", resourceOwnerID: "u-1" };
    const ctx = buildStateContext(r, tc);
    const want: [string, unknown][] = [
      ["from", r.from], ["to", r.to], ["event", r.event], ["currentState", tc.currentState],
      ["user", tc.user], ["resource", tc.resource], ["userID", tc.userID], ["resourceOwnerID", tc.resourceOwnerID],
    ];
    for (const [k, v] of want) expect(ctx.get(k)).toBe(v);
    expect(ctx.get("metadata")).toEqual({ k: "v" });
  });

  it("can allowed / state mismatch", () => {
    const m = newMachine();
    m.add("pending", "accept", "accepted", currentGraph());
    expect(m.can(req, { currentState: "pending" })).toBeGreaterThan(0);
    expect(m.can(req, { currentState: "accepted" })).toBeLessThanOrEqual(0);
  });

  it("can expired with override", () => {
    const m = newMachine();
    const expiresAt = new Date(Date.now() - 3600_000);
    const g = new Graph("proposal:accept");
    const current = g.rule(IsCurrentState).with(fromSpec).with(currentSpec);
    const expired = g.counter(IsExpired).with(new ExpirySpec(expiresAt));
    const override = g.except(isAdmin);
    expired.attacks(current);
    override.attacks(expired);
    m.add("pending", "accept", "accepted", g);
    expect(m.can(req, { currentState: "pending", resource: { ExpiresAt: expiresAt } })).toBeGreaterThan(0);
  });

  it("can empty graph / unregistered / cycle", () => {
    const m = newMachine();
    m.add("pending", "accept", "accepted", new Graph("proposal:accept"));
    expect(m.can(req, { currentState: "pending" })).toBe(-1);
    expect(() => newMachine().can(req, { currentState: "pending" })).toThrow("no transition registered for pending:accept");
    const mc = newMachine();
    mc.add("pending", "accept", "accepted", cycleGraph());
    expect(() => mc.can(req, { currentState: "pending" })).toThrow();
  });

  it("canTrace", () => {
    const m = newMachine();
    const g = currentGraph();
    g.rule(isAuth);
    m.add("pending", "accept", "accepted", g);
    const r = m.canTrace(req, { currentState: "pending" });
    expect(r.verdict).toBeGreaterThan(0);
    expect([r.from, r.to, r.event]).toEqual(["pending", "accepted", "accept"]);
    expect(r.trace.length).toBeGreaterThan(0);
  });

  it("canTrace empty graph / unregistered / cycle", () => {
    const m = newMachine();
    m.add("pending", "accept", "accepted", new Graph("proposal:accept"));
    expect(m.canTrace(req, { currentState: "pending" })).toEqual({ verdict: -1, from: "pending", to: "accepted", event: "accept", trace: [] });
    expect(() => newMachine().canTrace(req, { currentState: "pending" })).toThrow();
    const mc = newMachine();
    mc.add("pending", "accept", "accepted", cycleGraph());
    expect(() => mc.canTrace(req, { currentState: "pending" })).toThrow();
  });

  it("mermaid", () => {
    expect(newMachine().mermaid()).toBe("stateDiagram-v2\n");
    const m = newMachine();
    const g1 = new Graph("proposal:accept");
    g1.rule(IsCurrentState);
    m.add("pending", "accept", "accepted", g1);
    const g2 = new Graph("proposal:reject");
    g2.rule(IsCurrentState);
    m.add("pending", "reject", "rejected", g2);
    const d = m.mermaid();
    expect(d).toContain("stateDiagram-v2");
    expect(d).toContain("pending --> accepted : accept");
    expect(d).toContain("pending --> rejected : reject");
  });
});
