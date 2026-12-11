from __future__ import annotations

from dataclasses import dataclass, field

from toulmin import TraceEntry


@dataclass
class TraceResult:
    """추적을 곁들인 전이 평가 결과(Go TraceResult)."""

    verdict: float = 0.0
    from_: str = ""
    to: str = ""
    event: str = ""
    trace: list[TraceEntry] = field(default_factory=list)
