import math
import os
from dataclasses import dataclass

import pytest
from toulmin import Graph, InSpec, MapContext, Specs

from tangostd.approve import (
    ApprovalContext, ApprovalRequest, ApproverSpec, Budget, Funcs, ThresholdSpec,
    has_approval_role, is_above_level, is_budget_frozen, is_ceo_override,
    is_direct_manager, is_small_amount, is_under_budget, is_urgent, new_flow,
)
from tangostd.approve.flow import _build_approve_context
from tangostd.approve.num_arg import _num_arg


class _MockOrgTree:
    def __init__(self, managers):
        self.managers = managers

    def is_direct_manager(self, approver_id: str, requester_id: str) -> bool:
        return self.managers.get(requester_id) == approver_id

    def level(self, user_id: str) -> int:
        return 0


@dataclass
class _Approver:
    ID: str = ""
    Role: str = ""
    Level: int = 0


def _in(name, v):
    return InSpec(name, value=v)


def _p(name, *path):
    return InSpec(name, list(path))


def _ctx(**kv):
    c = MapContext()
    for k, v in kv.items():
        c.set(k, v)
    return c


def _check(fn, ctx, cases):
    for name, specs, want, want_err in cases:
        got, ev = fn(ctx, Specs(specs))
        assert got == want and isinstance(ev, Exception) == want_err, (name, got, ev)


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_specs():
    for s in (ApproverSpec(), ApproverSpec("manager", 3)):
        assert s.spec_name() == "ApproverSpec"
        s.validate()
    assert ThresholdSpec().spec_name() == "ThresholdSpec"
    for m in (-1, 0):
        with pytest.raises(ValueError):
            ThresholdSpec(m).validate()
    ThresholdSpec(10000).validate()


def test_build_approve_context():
    req = ApprovalRequest(1234.5, "travel", "u1", "flight tickets", {"trip": "seoul"})
    tree = _MockOrgTree({"u1": "m1"})
    ac = ApprovalContext("some-approver", "m1", "manager", 2, Budget(500, False), tree, {"region": "kr"})
    ctx = _build_approve_context(req, ac)
    want = {
        "amount": req.amount, "category": req.category, "requesterID": req.requester_id,
        "description": req.description, "requestMetadata": req.metadata, "approver": ac.approver,
        "approverID": ac.approver_id, "approverRole": ac.approver_role, "approverLevel": ac.approver_level,
        "budget": ac.budget, "orgTree": ac.org_tree, "metadata": ac.metadata,
    }
    for k, v in want.items():
        assert ctx.get(k) == v, k


def test_flow_add_step_and_new_flow():
    f = new_flow("expense")
    assert f.name == "expense" and f.steps == []
    g1, g2 = Graph("step1"), Graph("step2")
    assert f.add_step("manager", g1) is f
    f.add_step("finance", g2).add_step("ceo", g1)
    assert [(s.name, s.graph) for s in f.steps] == [("manager", g1), ("finance", g2), ("ceo", g1)]


def test_flow_evaluate_errors_and_empty():
    def cycle_a(ctx, specs):
        return 1, None

    def cycle_b(ctx, specs):
        return 1, None

    g = Graph("expense:cyclic")
    a = g.rule(cycle_a)
    b = g.counter(cycle_b)
    b.attacks(a)
    a.attacks(b)
    with pytest.raises(Exception):
        new_flow("expense").add_step("manager", g).evaluate(ApprovalRequest(amount=100), lambda s: ApprovalContext())
    r = new_flow("expense").add_step("manager", Graph("expense:empty")).evaluate(
        ApprovalRequest(amount=100), lambda s: ApprovalContext())
    assert not r.approved and len(r.steps) == 1 and r.steps[0].verdict == -1


def test_non_finite():
    ctx = MapContext()
    budget = Budget(remaining=1000)
    cases = [
        (is_small_amount, [_in("amount", math.nan), _in("max", 100.0)], -1),
        (is_small_amount, [_in("amount", -math.inf), _in("max", 100.0)], -1),
        (is_small_amount, [_in("amount", 50.0), _in("max", 100.0)], 1),
        (is_under_budget, [_in("amount", math.nan), _in("budget", budget)], -1),
        (is_under_budget, [_in("amount", 10.0), _in("budget", budget)], 1),
        (is_above_level, [_in("approver-level", math.inf), _in("level", 3)], -1),
        (has_approval_role, [_in("approver-role", ""), _in("role", "")], -1),
        (has_approval_role, [_in("approver-role", "cfo"), _in("role", "cfo")], 1),
    ]
    for fn, specs, want in cases:
        assert fn(ctx, Specs(specs))[0] == want, (fn.__name__, specs)


def test_num_arg():
    cases = [
        ([], None), ([_in("n", 1.5)], 1.5), ([_in("n", 7)], 7), ([_in("n", None)], None),
        ([_in("n", "5")], None), ([_in("n", math.nan)], None), ([_in("n", math.inf)], None),
        ([_in("n", True)], None),
    ]
    for specs, want in cases:
        if want is None:
            with pytest.raises((ValueError, TypeError)):
                _num_arg(MapContext(), Specs(specs), "n")
        else:
            assert _num_arg(MapContext(), Specs(specs), "n") == want


def test_has_approval_role_inputs():
    have = _in("approver-role", "finance")
    _check(has_approval_role, _ctx(approverRole="manager"), [
        ("missing approver-role", [ApproverSpec(role="finance")], -1, True),
        ("spec match", [have, ApproverSpec(role="finance")], 1, False),
        ("spec mismatch", [have, ApproverSpec(role="manager")], -1, False),
        ("role input match", [have, _in("role", "finance")], 1, False),
        ("role input mismatch", [have, _in("role", "ceo")], -1, False),
        ("role input missing", [have], -1, True),
        ("approver-role from ctx path", [_p("approver-role", "approverRole"), ApproverSpec(role="manager")], 1, False),
    ])


def test_is_above_level_inputs():
    lv = _in("approver-level", 3)
    _check(is_above_level, _ctx(approverLevel=5), [
        ("missing approver-level", [ApproverSpec(level=1)], -1, True),
        ("non-numeric approver-level", [_in("approver-level", "high"), ApproverSpec(level=1)], -1, True),
        ("spec above", [lv, ApproverSpec(level=2)], 1, False),
        ("spec equal", [lv, ApproverSpec(level=3)], 1, False),
        ("spec below", [lv, ApproverSpec(level=4)], -1, False),
        ("level input above", [lv, _in("level", 2)], 1, False),
        ("level input below", [lv, _in("level", 5)], -1, False),
        ("level input missing", [lv], -1, True),
        ("approver-level from ctx path", [_p("approver-level", "approverLevel"), _in("level", 5)], 1, False),
    ])


def test_is_budget_frozen_inputs():
    _check(is_budget_frozen, _ctx(budget=Budget(frozen=True)), [
        ("frozen", [_in("budget", Budget(frozen=True))], 1, False),
        ("not frozen", [_in("budget", Budget())], -1, False),
        ("frozen from ctx path", [_p("budget", "budget")], 1, False),
        ("missing", [], -1, True),
        ("wrong type", [_in("budget", "not-a-budget")], -1, True),
        ("nil budget", [_in("budget", None)], -1, True),
    ])


def test_is_ceo_override_inputs():
    _check(is_ceo_override, _ctx(approverRole="ceo"), [
        ("ceo from ctx path", [_p("approver-role", "approverRole")], 1, False),
        ("not ceo", [_in("approver-role", "manager")], -1, False),
        ("missing", [], -1, True),
        ("wrong type", [_in("approver-role", 42)], -1, True),
    ])


def test_is_direct_manager_inputs():
    tree = _in("org-tree", _MockOrgTree({"emp-1": "mgr-1"}))
    approver, requester = _in("approver-id", "mgr-1"), _in("requester-id", "emp-1")
    _check(is_direct_manager, MapContext(), [
        ("direct manager", [tree, approver, requester], 1, False),
        ("not direct manager", [tree, _in("approver-id", "mgr-2"), requester], -1, False),
        ("missing org-tree", [approver, requester], -1, True),
        ("wrong-type org-tree", [_in("org-tree", "not-a-tree"), approver, requester], -1, True),
        ("nil org-tree", [_in("org-tree", None), approver, requester], -1, True),
        ("missing approver-id", [tree, requester], -1, True),
        ("missing requester-id", [tree, approver], -1, True),
    ])


def test_is_small_amount_inputs():
    amount = _in("amount", 10000)
    _check(is_small_amount, _ctx(amount=5000.0), [
        ("missing amount", [ThresholdSpec(10000)], -1, True),
        ("non-numeric amount", [_in("amount", "5000"), ThresholdSpec(10000)], -1, True),
        ("spec small", [amount, ThresholdSpec(20000)], 1, False),
        ("spec equal", [amount, ThresholdSpec(10000)], 1, False),
        ("spec large", [amount, ThresholdSpec(5000)], -1, False),
        ("max input small", [amount, _in("max", 10000)], 1, False),
        ("max input large", [amount, _in("max", 9999)], -1, False),
        ("max input missing", [amount], -1, True),
        ("amount from ctx path", [_p("amount", "amount"), ThresholdSpec(10000)], 1, False),
    ])


def test_is_under_budget_inputs():
    amount = _in("amount", 10000)
    _check(is_under_budget, _ctx(amount=5000.0, budget=Budget(remaining=10000)), [
        ("under", [amount, _in("budget", Budget(remaining=20000))], 1, False),
        ("equal", [amount, _in("budget", Budget(remaining=10000))], 1, False),
        ("over", [amount, _in("budget", Budget(remaining=5000))], -1, False),
        ("from ctx paths", [_p("amount", "amount"), _p("budget", "budget")], 1, False),
        ("missing amount", [_in("budget", Budget(remaining=20000))], -1, True),
        ("missing budget", [amount], -1, True),
        ("wrong-type budget", [amount, _in("budget", "not-a-budget")], -1, True),
        ("nil budget", [amount, _in("budget", None)], -1, True),
    ])


def test_is_urgent_inputs():
    _check(is_urgent, _ctx(requestMetadata={"urgent": True}), [
        ("urgent from ctx path", [_p("request-metadata", "requestMetadata")], 1, False),
        ("no urgent key", [_in("request-metadata", {})], -1, False),
        ("non-bool urgent", [_in("request-metadata", {"urgent": "yes"})], -1, False),
        ("missing", [], -1, True),
        # Go의 형 있는 nil 맵은 파이썬에 없다: None은 null 입력이라 오류다.
        ("null", [_in("request-metadata", None)], -1, True),
        ("wrong type", [_in("request-metadata", "not-a-map")], -1, True),
    ])


def _manager_graph():
    g = Graph("expense:manager")
    g.rule(is_direct_manager).with_spec(_p("org-tree", "orgTree")).with_spec(
        _p("approver-id", "approverID")).with_spec(_p("requester-id", "requesterID"))
    return g


def test_flow_all_passed():
    org = _MockOrgTree({"emp-1": "mgr-1"})
    g = _manager_graph()
    g.rule(is_under_budget).with_spec(_p("amount", "amount")).with_spec(_p("budget", "budget"))
    r = new_flow("expense").add_step("manager", g).evaluate(
        ApprovalRequest(amount=5000, requester_id="emp-1"),
        lambda s: ApprovalContext(approver=_Approver(ID="mgr-1"), approver_id="mgr-1",
                                  budget=Budget(remaining=10000), org_tree=org))
    assert r.approved


def test_flow_ceo_override():
    g = Graph("expense:finance")
    budget = g.rule(is_under_budget).with_spec(_p("amount", "amount")).with_spec(_p("budget", "budget"))
    frozen = g.counter(is_budget_frozen).with_spec(_p("budget", "budget"))
    ceo = g.except_(is_ceo_override).with_spec(_p("approver-role", "approverRole"))
    frozen.attacks(budget)
    ceo.attacks(frozen)
    r = new_flow("expense").add_step("finance", g).evaluate(
        ApprovalRequest(amount=5000),
        lambda s: ApprovalContext(approver=_Approver(Role="ceo"), approver_role="ceo",
                                  budget=Budget(remaining=10000, frozen=True)))
    assert r.approved


def test_flow_frozen_with_urgent_defeat():
    g = Graph("expense:manager")
    budget = g.rule(is_under_budget).with_spec(_p("amount", "amount")).with_spec(_p("budget", "budget"))
    frozen = g.counter(is_budget_frozen).with_spec(_p("budget", "budget"))
    urgent = g.except_(is_urgent).with_spec(_p("request-metadata", "requestMetadata"))
    frozen.attacks(budget)
    urgent.attacks(frozen)
    r = new_flow("expense").add_step("manager", g).evaluate(
        ApprovalRequest(amount=5000, metadata={"urgent": True}),
        lambda s: ApprovalContext(budget=Budget(remaining=10000, frozen=True)))
    assert r.approved


def test_flow_multi_step_second_rejects():
    org = _MockOrgTree({"emp-1": "mgr-1"})
    g2 = Graph("expense:finance")
    g2.rule(has_approval_role).with_spec(_p("approver-role", "approverRole")).with_spec(ApproverSpec(role="finance"))
    ctxs = {
        "manager": ApprovalContext(approver=_Approver(ID="mgr-1"), approver_id="mgr-1", org_tree=org),
        "finance": ApprovalContext(approver=_Approver(Role="manager"), approver_role="manager"),
    }
    r = new_flow("expense").add_step("manager", _manager_graph()).add_step("finance", g2).evaluate(
        ApprovalRequest(requester_id="emp-1"), lambda s: ctxs[s])
    assert not r.approved and len(r.steps) == 2


def test_flow_step_rejected():
    org = _MockOrgTree({"emp-1": "mgr-1"})
    r = new_flow("expense").add_step("manager", _manager_graph()).evaluate(
        ApprovalRequest(requester_id="emp-1"),
        lambda s: ApprovalContext(approver=_Approver(ID="mgr-2"), approver_id="mgr-2", org_tree=org))
    assert not r.approved


def test_single_rules_from_ctx():
    for role, have, want in [("finance", "finance", 1), ("finance", "manager", -1)]:
        assert has_approval_role(_ctx(approverRole=have), Specs([_p("approver-role", "approverRole"), ApproverSpec(role=role)]))[0] == want
    for level, mn, want in [(5, 3, 1), (3, 3, 1), (2, 3, -1)]:
        assert is_above_level(_ctx(approverLevel=level), Specs([_p("approver-level", "approverLevel"), ApproverSpec(level=mn)]))[0] == want
    for amount, th, want in [(5000, 10000, 1), (10000, 10000, 1), (15000, 10000, -1)]:
        assert is_small_amount(_ctx(amount=float(amount)), Specs([_p("amount", "amount"), ThresholdSpec(th)]))[0] == want
    for meta, want in [({"urgent": True}, 1), ({}, -1)]:
        assert is_urgent(_ctx(requestMetadata=meta), Specs([_p("request-metadata", "requestMetadata")]))[0] == want
