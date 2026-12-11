from __future__ import annotations

from dataclasses import dataclass, field
from typing import Generic, TypeVar

T = TypeVar("T")


@dataclass
class Cursor(Generic[T]):
    """커서 기반 목록 응답(Go Cursor[T]; JSON 키 items, next_cursor, has_next)."""
    items: list[T] = field(default_factory=list)
    next_cursor: str = ""
    has_next: bool = False
