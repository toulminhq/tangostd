#define _POSIX_C_SOURCE 200809L
#include <tangostd/approve.h>

/* Funcs — approve 패키지의 TANGO 호출 함수 (결재 rule).
   role·level은 타입 ApproverSpec, max는 타입 ThresholdSpec가 붙어 있으면 그것에서도 받는다. */
static const toulmin_func_entry entries[] = {
    {"HasApprovalRole", tangostd_approve_has_approval_role, NULL, "\n"
                                                                  "in:\n"
                                                                  "  approver-role: string\n"
                                                                  "  role: string\n"},
    {"IsAboveLevel", tangostd_approve_is_above_level, NULL, "\n"
                                                            "in:\n"
                                                            "  approver-level: int64\n"
                                                            "  level: int64\n"},
    {"IsBudgetFrozen", tangostd_approve_is_budget_frozen, NULL, "\n"
                                                                "in:\n"
                                                                "  budget: \"*Budget\"\n"},
    {"IsCEOOverride", tangostd_approve_is_ceo_override, NULL, "\n"
                                                              "in:\n"
                                                              "  approver-role: string\n"},
    {"IsDirectManager", tangostd_approve_is_direct_manager, NULL, "\n"
                                                                  "in:\n"
                                                                  "  org-tree: OrgTree\n"
                                                                  "  approver-id: string\n"
                                                                  "  requester-id: string\n"},
    {"IsSmallAmount", tangostd_approve_is_small_amount, NULL, "\n"
                                                              "in:\n"
                                                              "  amount: float64\n"
                                                              "  max: float64\n"},
    {"IsUnderBudget", tangostd_approve_is_under_budget, NULL, "\n"
                                                              "in:\n"
                                                              "  amount: float64\n"
                                                              "  budget: \"*Budget\"\n"},
    {"IsUrgent", tangostd_approve_is_urgent, NULL, "\n"
                                                   "in:\n"
                                                   "  request-metadata: map[string]any\n"},
};

const toulmin_registry tangostd_approve_funcs = {entries, sizeof entries / sizeof entries[0]};
