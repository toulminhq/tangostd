from toulmin import FuncEntry, Registry

from .rules import (
    has_approval_role, is_above_level, is_budget_frozen, is_ceo_override,
    is_direct_manager, is_small_amount, is_under_budget, is_urgent,
)

# Funcs: TANGO 문서가 이 패키지에서 부를 수 있는 함수 목록.
# role·level은 ApproverSpec, max는 ThresholdSpec으로도 받는다.
Funcs = Registry({
    "HasApprovalRole": FuncEntry(fn=has_approval_role, usage="""
in:
  approver-role: string
  role: string
"""),
    "IsAboveLevel": FuncEntry(fn=is_above_level, usage="""
in:
  approver-level: int64
  level: int64
"""),
    "IsBudgetFrozen": FuncEntry(fn=is_budget_frozen, usage="""
in:
  budget: "*Budget"
"""),
    "IsCEOOverride": FuncEntry(fn=is_ceo_override, usage="""
in:
  approver-role: string
"""),
    "IsDirectManager": FuncEntry(fn=is_direct_manager, usage="""
in:
  org-tree: OrgTree
  approver-id: string
  requester-id: string
"""),
    "IsSmallAmount": FuncEntry(fn=is_small_amount, usage="""
in:
  amount: float64
  max: float64
"""),
    "IsUnderBudget": FuncEntry(fn=is_under_budget, usage="""
in:
  amount: float64
  budget: "*Budget"
"""),
    "IsUrgent": FuncEntry(fn=is_urgent, usage="""
in:
  request-metadata: map[string]any
"""),
})
