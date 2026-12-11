from __future__ import annotations

from dataclasses import dataclass, field
from typing import Generic, TypeVar

T = TypeVar("T")


@dataclass
class Page(Generic[T]):
    """오프셋 기반 목록 응답(Go Page[T]; JSON 키 items, total)."""
    items: list[T] = field(default_factory=list)
    total: int = 0
