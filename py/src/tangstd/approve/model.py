from __future__ import annotations

from dataclasses import dataclass
from typing import Protocol, runtime_checkable


@runtime_checkable
class OrgTree(Protocol):
    """조직 계층 조회(Go OrgTree)."""

    def is_direct_manager(self, approver_id: str, requester_id: str) -> bool: ...

    def level(self, user_id: str) -> int: ...


@dataclass
class Budget:
    """예산 상태(Go Budget)."""
    remaining: float = 0.0
    frozen: bool = False


@dataclass
class ApproverSpec:
    """결재자 기준(Go ApproverSpec): role은 HasApprovalRole, level은 IsAboveLevel용."""
    role: str = ""
    level: int = 0

    def spec_name(self) -> str:
        return "ApproverSpec"

    def validate(self) -> None:
        return None


@dataclass
class ThresholdSpec:
    """금액 기준(Go ThresholdSpec)."""
    max: float = 0.0

    def spec_name(self) -> str:
        return "ThresholdSpec"

    def validate(self) -> None:
        if self.max <= 0:
            raise ValueError("ThresholdSpec: max must be positive")
