import { describe, it, expect } from "vitest";
import { Graph, InSpec } from "toulmin";
import {
  IsDirectManager, IsUnderBudget, IsBudgetFrozen, IsCEOOverride, IsUrgent, HasApprovalRole,
  ApproverSpec, Flow, newFlow, type OrgTree,
} from "../../src/approve/index.js";
import { buildApproveContext } from "../../src/approve/flow.js";

const p = (name: string, path: string) => new InSpec({ name, path: [path] });

function mockOrgTree(managers: Record<string, string>): OrgTree {
  return { isDirectManager: (a, r) => managers[r] === a, level: () => 0 };
}

function managerGraph(): Graph {
  const g = new Graph("expense:manager");
  g.rule(IsDirectManager).with(p("org-tree", "orgTree")).with(p("approver-id", "approverID")).with(p("requester-id", "requesterID"));
  return g;
}

describe("approve flow", () => {
  it("newFlow", () => {
    const f = newFlow("expense");
    expect(f).toBeInstanceOf(Flow);
    expect(f.name).toBe("expense");
    expect(f.steps).toHaveLength(0);
  });

  it("addStep", () => {
    const f = newFlow("expense");
    const g1 = new Graph("step1");
    const g2 = new Graph("step2");
    expect(f.addStep("manager", g1)).toBe(f);
    expect(f.steps).toHaveLength(1);
    expect(f.steps[0].name).toBe("manager");
    expect(f.steps[0].graph).toBe(g1);
    f.addStep("finance", g2).addStep("ceo", g1);
    expect(f.steps.map(s => s.name)).toEqual(["manager", "finance", "ceo"]);
    expect(f.steps[1].graph).toBe(g2);
    expect(f.steps[2].graph).toBe(g1);
  });

  it("buildApproveContext", () => {
    const req = { amount: 1234.5, category: "travel", requesterID: "u1", description: "flight tickets", metadata: { trip: "seoul" } };
    const tree = mockOrgTree({ u1: "m1" });
    const ac = { approver: "some-approver", approverID: "m1", approverRole: "manager", approverLevel: 2, budget: { remaining: 500, frozen: false }, orgTree: tree, metadata: { region: "kr" } };
    const ctx = buildApproveContext(req, ac);
    const want: [string, unknown][] = [
      ["amount", req.amount], ["category", req.category], ["requesterID", req.requesterID], ["description", req.description],
      ["requestMetadata", req.metadata], ["approver", ac.approver], ["approverID", ac.approverID], ["approverRole", ac.approverRole],
      ["approverLevel", ac.approverLevel], ["budget", ac.budget], ["orgTree", ac.orgTree], ["metadata", ac.metadata],
    ];
    for (const [k, v] of want) expect(ctx.get(k), k).toBe(v);
  });

  it("graph error / no results", () => {
    const g = new Graph("expense:cyclic");
    const a = g.rule(function cycleA(): [number, unknown] { return [1, null]; });
    const b = g.counter(function cycleB(): [number, unknown] { return [1, null]; });
    b.attacks(a);
    a.attacks(b);
    expect(() => newFlow("expense").addStep("manager", g).evaluate({ amount: 100 }, () => ({}))).toThrow();
    const r = newFlow("expense").addStep("manager", new Graph("expense:empty")).evaluate({ amount: 100 }, () => ({}));
    expect(r.approved).toBe(false);
    expect(r.steps).toHaveLength(1);
    expect(r.steps[0].verdict).toBe(-1);
  });

  it("all passed", () => {
    const g = managerGraph();
    g.rule(IsUnderBudget).with(p("amount", "amount")).with(p("budget", "budget"));
    const r = newFlow("expense").addStep("manager", g).evaluate({ amount: 5000, requesterID: "emp-1" }, () => ({
      approver: { id: "mgr-1" }, approverID: "mgr-1", budget: { remaining: 10000, frozen: false }, orgTree: mockOrgTree({ "emp-1": "mgr-1" }),
    }));
    expect(r.approved).toBe(true);
  });

  it("step rejected", () => {
    const r = newFlow("expense").addStep("manager", managerGraph()).evaluate({ requesterID: "emp-1" }, () => ({
      approver: { id: "mgr-2" }, approverID: "mgr-2", orgTree: mockOrgTree({ "emp-1": "mgr-1" }),
    }));
    expect(r.approved).toBe(false);
  });

  it("multi-step second rejects", () => {
    const g2 = new Graph("expense:finance");
    g2.rule(HasApprovalRole).with(p("approver-role", "approverRole")).with(new ApproverSpec({ role: "finance" }));
    const org = mockOrgTree({ "emp-1": "mgr-1" });
    const r = newFlow("expense").addStep("manager", managerGraph()).addStep("finance", g2).evaluate({ requesterID: "emp-1" }, step => {
      if (step === "manager") return { approver: { id: "mgr-1" }, approverID: "mgr-1", orgTree: org };
      if (step === "finance") return { approver: { role: "manager" }, approverRole: "manager" };
      return null;
    });
    expect(r.approved).toBe(false);
    expect(r.steps.map(s => s.name)).toEqual(["manager", "finance"]);
  });

  it("CEO override defeats frozen", () => {
    const g = new Graph("expense:finance");
    const budget = g.rule(IsUnderBudget).with(p("amount", "amount")).with(p("budget", "budget"));
    const frozen = g.counter(IsBudgetFrozen).with(p("budget", "budget"));
    const ceo = g.except(IsCEOOverride).with(p("approver-role", "approverRole"));
    frozen.attacks(budget);
    ceo.attacks(frozen);
    const r = newFlow("expense").addStep("finance", g).evaluate({ amount: 5000 }, () => ({
      approver: { role: "ceo" }, approverRole: "ceo", budget: { remaining: 10000, frozen: true },
    }));
    expect(r.approved).toBe(true);
  });

  it("urgent defeats frozen", () => {
    const g = new Graph("expense:manager");
    const budget = g.rule(IsUnderBudget).with(p("amount", "amount")).with(p("budget", "budget"));
    const frozen = g.counter(IsBudgetFrozen).with(p("budget", "budget"));
    const urgent = g.except(IsUrgent).with(p("request-metadata", "requestMetadata"));
    frozen.attacks(budget);
    urgent.attacks(frozen);
    const r = newFlow("expense").addStep("manager", g).evaluate({ amount: 5000, metadata: { urgent: true } }, () => ({
      budget: { remaining: 10000, frozen: true },
    }));
    expect(r.approved).toBe(true);
  });
});
