from __future__ import annotations

from .._verdict import minimum

from dataclasses import dataclass
from typing import Any, Callable

from toulmin import EvalOption, MapContext

from .model import ApprovalContext, ApprovalRequest, FlowResult, StepResult

# StepContextFunc: 단계 이름을 받아 그 단계의 ApprovalContext를 돌려준다(Go StepContextFunc).
StepContextFunc = Callable[[str], ApprovalContext]


@dataclass
class Step:
    """결재 단계 하나(Go Step)."""
    name: str
    graph: Any


def _build_approve_context(req: ApprovalRequest, ac: ApprovalContext) -> MapContext:
    """요청과 결재 사실을 toulmin Context로 옮긴다(Go buildApproveContext)."""
    ctx = MapContext()
    ctx.set("amount", req.amount)
    ctx.set("category", req.category)
    ctx.set("requesterID", req.requester_id)
    ctx.set("description", req.description)
    ctx.set("requestMetadata", req.metadata)
    ctx.set("approver", ac.approver)
    ctx.set("approverID", ac.approver_id)
    ctx.set("approverRole", ac.approver_role)
    ctx.set("approverLevel", ac.approver_level)
    ctx.set("budget", ac.budget)
    ctx.set("orgTree", ac.org_tree)
    ctx.set("metadata", ac.metadata)
    return ctx


class Flow:
    """다단계 결재 흐름(Go Flow)."""

    def __init__(self, name: str) -> None:
        self.name = name
        self.steps: list[Step] = []

    def add_step(self, name: str, g: Any) -> "Flow":
        """결재 단계를 붙이고 자신을 돌려준다(Go AddStep)."""
        self.steps.append(Step(name=name, graph=g))
        return self

    def evaluate(self, req: ApprovalRequest, ctx_builder: StepContextFunc) -> FlowResult:
        """단계를 차례로 평가한다(Go Evaluate). 모든 단계가 verdict > 0이어야 승인이며
        처음 실패한 단계에서 멈춘다. 그래프 평가 오류는 그대로 던진다."""
        result = FlowResult(approved=True)
        for step in self.steps:
            ctx = _build_approve_context(req, ctx_builder(step.name))
            results = step.graph.evaluate(ctx, EvalOption(trace=True))
            if results:
                verdict, trace = minimum(results)
            else:
                verdict, trace = -1.0, []
            result.steps.append(StepResult(name=step.name, verdict=verdict, trace=trace))
            if verdict <= 0:
                result.approved = False
                return result
        return result


def new_flow(name: str) -> Flow:
    """빈 Flow를 만든다(Go NewFlow)."""
    return Flow(name)
