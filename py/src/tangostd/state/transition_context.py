from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any


@dataclass
class TransitionContext:
    """전이 평가에 쓰는 요청별 사실(Go TransitionContext)."""

    current_state: str = ""
    user: Any = None
    resource: Any = None
    metadata: dict[str, Any] = field(default_factory=dict)
    user_id: str = ""
    resource_owner_id: str = ""
