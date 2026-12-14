from __future__ import annotations

from .._verdict import minimum

from toulmin import EvalOption, Graph

from .build_state_context import _build_state_context
from .trace_result import TraceResult
from .transition import _Transition
from .transition_context import TransitionContext
from .transition_request import TransitionRequest


class Machine:
    """상태 전이 그래프 모음(Go Machine). 키는 "from:event"."""

    def __init__(self) -> None:
        self._transitions: dict[str, _Transition] = {}
        self._order: list[str] = []  # Mermaid용 등록 순서

    def add(self, from_: str, event: str, to: str, g: Graph) -> None:
        """전이 그래프를 등록한다(Go Add)."""
        key = from_ + ":" + event
        self._transitions[key] = _Transition(from_=from_, event=event, to=to, graph=g)
        self._order.append(key)

    def _lookup(self, req: TransitionRequest) -> _Transition:
        t = self._transitions.get(req.from_ + ":" + req.event)
        if t is None:
            raise LookupError(f"no transition registered for {req.from_}:{req.event}")
        return t

    def can(self, req: TransitionRequest, tctx: TransitionContext) -> float:
        """전이가 허용되는지 평가해 판정값을 돌려준다(Go Can). 등록 안 된 전이는 LookupError,
        그래프 오류(순환 등)는 엔진 예외를 그대로 던진다. 규칙이 없는 그래프는 -1."""
        t = self._lookup(req)
        results = t.graph.evaluate(_build_state_context(req, tctx))
        if not results:
            return -1.0
        return minimum(results)[0]

    def can_trace(self, req: TransitionRequest, tctx: TransitionContext) -> TraceResult:
        """추적을 켜고 전이를 평가한다(Go CanTrace). 오류는 can과 같게 던진다."""
        t = self._lookup(req)
        results = t.graph.evaluate(_build_state_context(req, tctx), EvalOption(trace=True))
        if not results:
            return TraceResult(verdict=-1.0, from_=t.from_, to=t.to, event=t.event)
        v, trace = minimum(results)
        return TraceResult(verdict=v, from_=t.from_, to=t.to, event=t.event,
                           trace=trace)

    def mermaid(self) -> str:
        """등록된 전이로 Mermaid stateDiagram-v2 글을 만든다(Go Mermaid)."""
        lines = ["stateDiagram-v2\n"]
        for key in self._order:
            t = self._transitions[key]
            lines.append(f"    {t.from_} --> {t.to} : {t.event}\n")
        return "".join(lines)


def new_machine() -> Machine:
    """빈 Machine을 만든다(Go NewMachine)."""
    return Machine()
