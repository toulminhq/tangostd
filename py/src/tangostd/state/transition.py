from __future__ import annotations

from dataclasses import dataclass

from toulmin import Graph


@dataclass
class _Transition:
    """등록된 전이의 메타데이터(Go transition)."""

    from_: str
    event: str
    to: str
    graph: Graph
