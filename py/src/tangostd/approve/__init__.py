"""approve — 결재 rule, 기준 Spec, 다단계 Flow(Go tangostd/approve)."""
from .flow import Flow, Step, StepContextFunc, new_flow
from .funcs import Funcs
from .rules import (
    has_approval_role, is_above_level, is_budget_frozen, is_ceo_override,
    is_direct_manager, is_small_amount, is_under_budget, is_urgent,
)
from .model import (
    ApprovalContext, ApprovalRequest, ApproverSpec, Budget, FlowResult, OrgTree,
    StepResult, ThresholdSpec,
)

__all__ = [
    "ApprovalContext", "ApprovalRequest", "ApproverSpec", "Budget", "Flow", "FlowResult",
    "Funcs", "OrgTree", "Step", "StepContextFunc", "StepResult", "ThresholdSpec",
    "has_approval_role", "is_above_level", "is_budget_frozen", "is_ceo_override",
    "is_direct_manager", "is_small_amount", "is_under_budget", "is_urgent", "new_flow",
]
