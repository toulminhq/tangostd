from __future__ import annotations

from typing import Any

from toulmin import Context, Specs, arg

from .num_arg import _num_arg
from .model import ApproverSpec, Budget, OrgTree, ThresholdSpec

_INPUT_ERRORS = (ValueError, TypeError)


def has_approval_role(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go HasApprovalRole): approver-role이 비어 있지 않고 원하는 역할과 같으면 +1.
    원하는 역할은 ApproverSpec.role(우선) 또는 입력 role. 입력 오류는 -1과 오류."""
    try:
        have = arg(ctx, specs, "approver-role", str)
        sp = specs.find("ApproverSpec")
        want = sp.role if isinstance(sp, ApproverSpec) else arg(ctx, specs, "role", str)
    except _INPUT_ERRORS as e:
        return -1, e
    if have == "" or have != want:
        return -1, None
    return 1, None


def is_above_level(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsAboveLevel): approver-level이 최소 단계 이상이면 +1.
    최소는 ApproverSpec.level(우선) 또는 입력 level. 입력 오류는 -1과 오류."""
    try:
        have = _num_arg(ctx, specs, "approver-level")
        sp = specs.find("ApproverSpec")
        min_level = float(sp.level) if isinstance(sp, ApproverSpec) else _num_arg(ctx, specs, "level")
    except _INPUT_ERRORS as e:
        return -1, e
    if have < min_level:
        return -1, None
    return 1, None


def is_budget_frozen(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsBudgetFrozen): budget이 동결이면 +1. 없거나 형이 틀리거나 None이면 -1과 오류."""
    try:
        b = arg(ctx, specs, "budget", Budget)
    except _INPUT_ERRORS as e:
        return -1, e
    if not b.frozen:
        return -1, None
    return 1, None


def is_ceo_override(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsCEOOverride): approver-role이 "ceo"면 +1. 입력 오류는 -1과 오류."""
    try:
        role = arg(ctx, specs, "approver-role", str)
    except _INPUT_ERRORS as e:
        return -1, e
    if role != "ceo":
        return -1, None
    return 1, None


def is_direct_manager(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsDirectManager): org-tree가 approver-id를 requester-id의 직속 상사로
    보고하면 +1. 입력 오류(없음·형 틀림·None)는 -1과 오류."""
    try:
        tree = arg(ctx, specs, "org-tree", OrgTree)
        approver_id = arg(ctx, specs, "approver-id", str)
        requester_id = arg(ctx, specs, "requester-id", str)
    except _INPUT_ERRORS as e:
        return -1, e
    if not tree.is_direct_manager(approver_id, requester_id):
        return -1, None
    return 1, None


def is_small_amount(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsSmallAmount): amount가 기준 이하면 +1. 기준은 ThresholdSpec.max(우선)
    또는 입력 max. 입력 오류는 -1과 오류."""
    try:
        amount = _num_arg(ctx, specs, "amount")
        sp = specs.find("ThresholdSpec")
        limit = sp.max if isinstance(sp, ThresholdSpec) else _num_arg(ctx, specs, "max")
    except _INPUT_ERRORS as e:
        return -1, e
    if amount > limit:
        return -1, None
    return 1, None


def is_under_budget(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsUnderBudget): amount가 budget.remaining 이하면 +1. 입력 오류는 -1과 오류."""
    try:
        amount = _num_arg(ctx, specs, "amount")
        b = arg(ctx, specs, "budget", Budget)
    except _INPUT_ERRORS as e:
        return -1, e
    if amount > b.remaining:
        return -1, None
    return 1, None


def is_urgent(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """rule(Go IsUrgent): request-metadata["urgent"]가 True면 +1(키 없음·bool 아님은 -1).
    없거나 None이거나 형이 틀리면 -1과 입력 오류."""
    try:
        meta = arg(ctx, specs, "request-metadata", dict)
    except _INPUT_ERRORS as e:
        return -1, e
    if meta.get("urgent") is not True:
        return -1, None
    return 1, None
