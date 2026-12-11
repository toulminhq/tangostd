from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any, Protocol, runtime_checkable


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
class ApprovalRequest:
    """결재 요청(Go ApprovalRequest)."""
    amount: float = 0.0
    category: str = ""
    requester_id: str = ""
    description: str = ""
    metadata: dict[str, Any] | None = None


@dataclass
class ApprovalContext:
    """단계별 결재자 사실(Go ApprovalContext)."""
    approver: Any = None
    approver_id: str = ""
    approver_role: str = ""
    approver_level: int = 0
    budget: Budget | None = None
    org_tree: OrgTree | None = None
    metadata: dict[str, Any] | None = None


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


@dataclass
class StepResult:
    """한 결재 단계의 결과(Go StepResult)."""
    name: str = ""
    verdict: float = 0.0
    trace: list = field(default_factory=list)


@dataclass
class FlowResult:
    """다단계 결재 결과(Go FlowResult)."""
    approved: bool = False
    steps: list[StepResult] = field(default_factory=list)
