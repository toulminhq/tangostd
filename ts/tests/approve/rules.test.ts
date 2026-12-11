import { describe, it, expect } from "vitest";
import { fileURLToPath } from "node:url";
import { newContext, registryCheck, InSpec, type Context, type Specs } from "toulmin";
import {
  Funcs, HasApprovalRole, IsAboveLevel, IsBudgetFrozen, IsCEOOverride, IsDirectManager, IsSmallAmount, IsUnderBudget, IsUrgent,
  ApproverSpec, ThresholdSpec, type OrgTree,
} from "../../src/approve/index.js";
import { numArg } from "../../src/approve/num-arg.js";

const dir = fileURLToPath(new URL("../../src/approve", import.meta.url));
type RuleFn = (ctx: Context, specs: Specs) => [number, unknown];
const inp = (name: string, value: unknown) => new InSpec({ name, value });
const path = (name: string, p: string) => new InSpec({ name, path: [p] });

/** mockOrgTree: managers maps requester → manager. */
function mockOrgTree(managers: Record<string, string>): OrgTree {
  return {
    isDirectManager: (approverID, requesterID) => managers[requesterID] === approverID,
    level: () => 0,
  };
}

function ctxOf(kv: Record<string, unknown>): Context {
  const ctx = newContext();
  for (const [k, v] of Object.entries(kv)) ctx.set(k, v);
  return ctx;
}

/** [name, specs, want verdict, wantErr]; evidence must be null when no error. */
function run(fn: RuleFn, ctx: Context, cases: [string, Specs, number, boolean][]): void {
  for (const [name, specs, want, wantErr] of cases) {
    const [got, ev] = fn(ctx, specs);
    const isErr = ev instanceof Error;
    expect({ name, got, isErr, nullEv: isErr || ev === null }).toEqual({ name, got: want, isErr: wantErr, nullEv: true });
  }
}

const budget = (remaining: number, frozen = false) => ({ remaining, frozen });

describe("approve rules", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("numArg", () => {
    const n = (v: unknown): Specs => [inp("n", v)];
    expect(() => numArg(newContext(), [], "n")).toThrow();
    expect(numArg(newContext(), n(1.5), "n")).toBe(1.5);
    expect(numArg(newContext(), n(7), "n")).toBe(7);
    expect(() => numArg(newContext(), n(null), "n")).toThrow();
    expect(() => numArg(newContext(), n("5"), "n")).toThrow('approve: input "n": want a number, got string');
    expect(() => numArg(newContext(), n(NaN), "n")).toThrow("NaN is not a finite number");
    expect(() => numArg(newContext(), n(Infinity), "n")).toThrow("+Inf is not a finite number");
  });

  it("non-finite", () => {
    const ctx = newContext();
    const b = budget(1000);
    const cases: [string, RuleFn, Specs, number][] = [
      ["IsSmallAmount NaN", IsSmallAmount, [inp("amount", NaN), inp("max", 100.0)], -1],
      ["IsSmallAmount -Inf", IsSmallAmount, [inp("amount", -Infinity), inp("max", 100.0)], -1],
      ["IsSmallAmount ok", IsSmallAmount, [inp("amount", 50.0), inp("max", 100.0)], 1],
      ["IsUnderBudget NaN", IsUnderBudget, [inp("amount", NaN), inp("budget", b)], -1],
      ["IsUnderBudget ok", IsUnderBudget, [inp("amount", 10.0), inp("budget", b)], 1],
      ["IsAboveLevel +Inf", IsAboveLevel, [inp("approver-level", Infinity), inp("level", 3)], -1],
      ["HasApprovalRole empty vs empty", HasApprovalRole, [inp("approver-role", ""), inp("role", "")], -1],
      ["HasApprovalRole same", HasApprovalRole, [inp("approver-role", "cfo"), inp("role", "cfo")], 1],
    ];
    for (const [name, fn, specs, want] of cases) expect(fn(ctx, specs)[0], name).toBe(want);
  });

  it("HasApprovalRole", () => {
    const have = inp("approver-role", "finance");
    run(HasApprovalRole, ctxOf({ approverRole: "manager" }), [
      ["missing approver-role", [new ApproverSpec({ role: "finance" })], -1, true],
      ["spec match", [have, new ApproverSpec({ role: "finance" })], 1, false],
      ["spec mismatch", [have, new ApproverSpec({ role: "manager" })], -1, false],
      ["role input match", [have, inp("role", "finance")], 1, false],
      ["role input mismatch", [have, inp("role", "ceo")], -1, false],
      ["role input missing", [have], -1, true],
      ["approver-role from ctx path", [path("approver-role", "approverRole"), new ApproverSpec({ role: "manager" })], 1, false],
    ]);
    for (const [role, h, want] of [["finance", "finance", 1], ["finance", "manager", -1]] as const) {
      expect(HasApprovalRole(ctxOf({ approverRole: h }), [path("approver-role", "approverRole"), new ApproverSpec({ role })])[0]).toBe(want);
    }
  });

  it("IsAboveLevel", () => {
    const lv = inp("approver-level", 3);
    run(IsAboveLevel, ctxOf({ approverLevel: 5 }), [
      ["missing approver-level", [new ApproverSpec({ level: 1 })], -1, true],
      ["non-numeric approver-level", [inp("approver-level", "high"), new ApproverSpec({ level: 1 })], -1, true],
      ["spec above", [lv, new ApproverSpec({ level: 2 })], 1, false],
      ["spec equal", [lv, new ApproverSpec({ level: 3 })], 1, false],
      ["spec below", [lv, new ApproverSpec({ level: 4 })], -1, false],
      ["level input above", [lv, inp("level", 2)], 1, false],
      ["level input below", [lv, inp("level", 5)], -1, false],
      ["level input missing", [lv], -1, true],
      ["approver-level from ctx path", [path("approver-level", "approverLevel"), inp("level", 5)], 1, false],
    ]);
    for (const [level, min, want] of [[5, 3, 1], [3, 3, 1], [2, 3, -1]]) {
      expect(IsAboveLevel(ctxOf({ approverLevel: level }), [path("approver-level", "approverLevel"), new ApproverSpec({ level: min })])[0]).toBe(want);
    }
  });

  it("IsBudgetFrozen", () => {
    run(IsBudgetFrozen, ctxOf({ budget: budget(0, true) }), [
      ["frozen", [inp("budget", budget(0, true))], 1, false],
      ["not frozen", [inp("budget", budget(0))], -1, false],
      ["frozen from ctx path", [path("budget", "budget")], 1, false],
      ["missing", [], -1, true],
      ["wrong type", [inp("budget", "not-a-budget")], -1, true],
      ["null budget", [inp("budget", null)], -1, true],
    ]);
    for (const [frozen, want] of [[true, 1], [false, -1]] as const) {
      expect(IsBudgetFrozen(ctxOf({ budget: budget(0, frozen) }), [path("budget", "budget")])[0]).toBe(want);
    }
  });

  it("IsCEOOverride", () => {
    run(IsCEOOverride, ctxOf({ approverRole: "ceo" }), [
      ["ceo from ctx path", [path("approver-role", "approverRole")], 1, false],
      ["not ceo", [inp("approver-role", "manager")], -1, false],
      ["missing", [], -1, true],
      ["wrong type", [inp("approver-role", 42)], -1, true],
    ]);
    for (const [role, want] of [["ceo", 1], ["manager", -1]] as const) {
      expect(IsCEOOverride(ctxOf({ approverRole: role }), [path("approver-role", "approverRole")])[0]).toBe(want);
    }
  });

  it("IsDirectManager", () => {
    const org = mockOrgTree({ "emp-1": "mgr-1" });
    const tree = inp("org-tree", org);
    const approver = inp("approver-id", "mgr-1");
    const requester = inp("requester-id", "emp-1");
    run(IsDirectManager, newContext(), [
      ["direct manager", [tree, approver, requester], 1, false],
      ["not direct manager", [tree, inp("approver-id", "mgr-2"), requester], -1, false],
      ["missing org-tree", [approver, requester], -1, true],
      ["wrong-type org-tree", [inp("org-tree", "not-a-tree"), approver, requester], -1, true],
      ["null org-tree", [inp("org-tree", null), approver, requester], -1, true],
      ["missing approver-id", [tree, requester], -1, true],
      ["missing requester-id", [tree, approver], -1, true],
    ]);
    const specs = [path("org-tree", "orgTree"), path("approver-id", "approverID"), path("requester-id", "requesterID")];
    for (const [id, want] of [["mgr-1", 1], ["mgr-2", -1]] as const) {
      expect(IsDirectManager(ctxOf({ requesterID: "emp-1", approverID: id, orgTree: org }), specs)[0]).toBe(want);
    }
  });

  it("IsSmallAmount", () => {
    const amount = inp("amount", 10000);
    run(IsSmallAmount, ctxOf({ amount: 5000.0 }), [
      ["missing amount", [new ThresholdSpec(10000)], -1, true],
      ["non-numeric amount", [inp("amount", "5000"), new ThresholdSpec(10000)], -1, true],
      ["spec small", [amount, new ThresholdSpec(20000)], 1, false],
      ["spec equal", [amount, new ThresholdSpec(10000)], 1, false],
      ["spec large", [amount, new ThresholdSpec(5000)], -1, false],
      ["max input small", [amount, inp("max", 10000)], 1, false],
      ["max input large", [amount, inp("max", 9999)], -1, false],
      ["max input missing", [amount], -1, true],
      ["amount from ctx path", [path("amount", "amount"), new ThresholdSpec(10000)], 1, false],
    ]);
    for (const [a, t, want] of [[5000, 10000, 1], [10000, 10000, 1], [15000, 10000, -1]]) {
      expect(IsSmallAmount(ctxOf({ amount: a }), [path("amount", "amount"), new ThresholdSpec(t)])[0]).toBe(want);
    }
  });

  it("IsUnderBudget", () => {
    const amount = inp("amount", 10000);
    run(IsUnderBudget, ctxOf({ amount: 5000.0, budget: budget(10000) }), [
      ["under", [amount, inp("budget", budget(20000))], 1, false],
      ["equal", [amount, inp("budget", budget(10000))], 1, false],
      ["over", [amount, inp("budget", budget(5000))], -1, false],
      ["from ctx paths", [path("amount", "amount"), path("budget", "budget")], 1, false],
      ["missing amount", [inp("budget", budget(20000))], -1, true],
      ["missing budget", [amount], -1, true],
      ["wrong-type budget", [amount, inp("budget", "not-a-budget")], -1, true],
      ["null budget", [amount, inp("budget", null)], -1, true],
    ]);
    const specs = [path("amount", "amount"), path("budget", "budget")];
    for (const [a, r, want] of [[5000, 10000, 1], [10000, 10000, 1], [15000, 10000, -1]]) {
      expect(IsUnderBudget(ctxOf({ amount: a, budget: budget(r) }), specs)[0]).toBe(want);
    }
  });

  it("IsUrgent", () => {
    const meta = (m: unknown): Specs => [inp("request-metadata", m)];
    const fromCtx: Specs = [path("request-metadata", "requestMetadata")];
    run(IsUrgent, ctxOf({ requestMetadata: { urgent: true } }), [
      ["urgent from ctx path", fromCtx, 1, false],
      ["no urgent key", meta({}), -1, false],
      // Go typed nil map gives -1 without error; TS null is Go's untyped nil, an input error.
      ["null map", meta(null), -1, true],
      ["non-bool urgent", meta({ urgent: "yes" }), -1, false],
      ["missing", [], -1, true],
      ["wrong type", meta("not-a-map"), -1, true],
    ]);
    for (const [m, want] of [[{ urgent: true }, 1], [{}, -1], [null, -1]] as const) {
      expect(IsUrgent(ctxOf({ requestMetadata: m }), fromCtx)[0]).toBe(want);
    }
  });

  it("specs", () => {
    for (const s of [new ApproverSpec(), new ApproverSpec({ role: "manager", level: 3 })]) {
      expect(s.specName()).toBe("ApproverSpec");
      expect(() => s.validate()).not.toThrow();
    }
    expect(new ThresholdSpec().specName()).toBe("ThresholdSpec");
    expect(new ThresholdSpec(10000).specName()).toBe("ThresholdSpec");
    expect(() => new ThresholdSpec(-1).validate()).toThrow("ThresholdSpec: max must be positive");
    expect(() => new ThresholdSpec(0).validate()).toThrow();
    expect(() => new ThresholdSpec(10000).validate()).not.toThrow();
  });
});
