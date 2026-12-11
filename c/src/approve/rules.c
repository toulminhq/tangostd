#define _POSIX_C_SOURCE 200809L
#include "approve_internal.h"

#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"

/* verdict를 쓰고 오류면 근거로 넘긴다(Go `return -1, err`). 언제나 TOULMIN_OK. */
static toulmin_status verdict(double v, toulmin_error *err, double *out_verdict, void **out_evidence) {
    *out_verdict = v;
    *out_evidence = err ? toulmin_value_error(err) : NULL;
    return TOULMIN_OK;
}

/* HasApprovalRole: approver-role이 비어 있지 않고 기준 역할과 같으면 +1, 아니면 -1. 기준은 ApproverSpec의
   Role(붙어 있으면), 아니면 role 입력. */
toulmin_status tangostd_approve_has_approval_role(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *have = NULL;
    toulmin_error *err = toulmin_arg(ctx, specs, n_specs, "approver-role", TOULMIN_VALUE_STRING, &have);
    if (err) return verdict(-1, err, out_verdict, out_evidence);
    size_t have_n = 0;
    const char *have_s = toulmin_value_as_string(have, &have_n);

    toulmin_value *want = NULL;
    const char *want_s;
    size_t want_n;
    const tangostd_approve_approver_spec *as = tangostd__approve_find_approver_spec(specs, n_specs);
    if (as) {
        want_s = as->role ? as->role : "";
        want_n = strlen(want_s);
    } else {
        err = toulmin_arg(ctx, specs, n_specs, "role", TOULMIN_VALUE_STRING, &want);
        if (err) {
            toulmin_value_release(have);
            return verdict(-1, err, out_verdict, out_evidence);
        }
        want_s = toulmin_value_as_string(want, &want_n);
    }
    bool match = have_n != 0 && have_n == want_n && memcmp(have_s, want_s, have_n) == 0;
    toulmin_value_release(have);
    toulmin_value_release(want);
    return verdict(match ? 1 : -1, NULL, out_verdict, out_evidence);
}

/* IsAboveLevel: approver-level이 최소 레벨 이상이면 +1. 최소는 ApproverSpec의 Level, 아니면 level 입력. */
toulmin_status tangostd_approve_is_above_level(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                               void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    double have, min_level;
    toulmin_error *err = tangostd__approve_num_arg(ctx, specs, n_specs, "approver-level", &have);
    if (err) return verdict(-1, err, out_verdict, out_evidence);
    const tangostd_approve_approver_spec *as = tangostd__approve_find_approver_spec(specs, n_specs);
    if (as) {
        min_level = (double)as->level;
    } else if ((err = tangostd__approve_num_arg(ctx, specs, n_specs, "level", &min_level)) != NULL) {
        return verdict(-1, err, out_verdict, out_evidence);
    }
    return verdict(have < min_level ? -1 : 1, NULL, out_verdict, out_evidence);
}

/* budget 입력(*Budget)을 읽는다. nil 포인터도 오류. 성공 시 *out 값 참조(호출자 release). */
static toulmin_error *budget_arg(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                 toulmin_value **out, const tangostd_approve_budget **b) {
    toulmin_error *err = tangostd__arg_ptr(ctx, specs, n_specs, "budget", TANGOSTD_APPROVE_BUDGET_TYPE, out);
    if (err) return err;
    *b = toulmin_value_ptr_data(*out);
    if (!*b) {
        toulmin_value_release(*out);
        *out = NULL;
        return toulmin_errorf("approve: input \"%s\" is nil", "budget");
    }
    return NULL;
}

/* IsBudgetFrozen: budget이 동결되었으면 +1. */
toulmin_status tangostd_approve_is_budget_frozen(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                 void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *v = NULL;
    const tangostd_approve_budget *b = NULL;
    toulmin_error *err = budget_arg(ctx, specs, n_specs, &v, &b);
    if (err) return verdict(-1, err, out_verdict, out_evidence);
    bool frozen = b->frozen;
    toulmin_value_release(v);
    return verdict(frozen ? 1 : -1, NULL, out_verdict, out_evidence);
}

/* IsCEOOverride: approver-role이 "ceo"이면 +1. */
toulmin_status tangostd_approve_is_ceo_override(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *role = NULL;
    toulmin_error *err = toulmin_arg(ctx, specs, n_specs, "approver-role", TOULMIN_VALUE_STRING, &role);
    if (err) return verdict(-1, err, out_verdict, out_evidence);
    size_t n = 0;
    const char *s = toulmin_value_as_string(role, &n);
    bool ceo = n == 3 && memcmp(s, "ceo", 3) == 0;
    toulmin_value_release(role);
    return verdict(ceo ? 1 : -1, NULL, out_verdict, out_evidence);
}

/* IsDirectManager: org-tree가 approver-id를 requester-id의 직속 상위자로 보고하면 +1. */
toulmin_status tangostd_approve_is_direct_manager(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *tree = NULL;
    char *approver_id = NULL, *requester_id = NULL;
    toulmin_error *err = tangostd__arg_ptr(ctx, specs, n_specs, "org-tree", TANGOSTD_APPROVE_ORG_TREE_TYPE, &tree);
    if (!err) err = tangostd__arg_string(ctx, specs, n_specs, "approver-id", &approver_id);
    if (!err) err = tangostd__arg_string(ctx, specs, n_specs, "requester-id", &requester_id);
    bool direct = false;
    if (!err) {
        const tangostd_approve_org_tree *t = toulmin_value_ptr_data(tree);
        direct = t && t->is_direct_manager && t->is_direct_manager(t->self, approver_id, requester_id);
    }
    toulmin_value_release(tree);
    free(approver_id);
    free(requester_id);
    if (err) return verdict(-1, err, out_verdict, out_evidence);
    return verdict(direct ? 1 : -1, NULL, out_verdict, out_evidence);
}

/* IsSmallAmount: amount가 임계값 이하면 +1. 임계값은 ThresholdSpec의 Max, 아니면 max 입력. */
toulmin_status tangostd_approve_is_small_amount(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    double amount, limit;
    toulmin_error *err = tangostd__approve_num_arg(ctx, specs, n_specs, "amount", &amount);
    if (err) return verdict(-1, err, out_verdict, out_evidence);
    const tangostd_approve_threshold_spec *ts = tangostd__approve_find_threshold_spec(specs, n_specs);
    if (ts) {
        limit = ts->max;
    } else if ((err = tangostd__approve_num_arg(ctx, specs, n_specs, "max", &limit)) != NULL) {
        return verdict(-1, err, out_verdict, out_evidence);
    }
    return verdict(amount > limit ? -1 : 1, NULL, out_verdict, out_evidence);
}

/* IsUnderBudget: amount가 budget.Remaining 이하면 +1. */
toulmin_status tangostd_approve_is_under_budget(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    double amount;
    toulmin_error *err = tangostd__approve_num_arg(ctx, specs, n_specs, "amount", &amount);
    if (err) return verdict(-1, err, out_verdict, out_evidence);
    toulmin_value *v = NULL;
    const tangostd_approve_budget *b = NULL;
    err = budget_arg(ctx, specs, n_specs, &v, &b);
    if (err) return verdict(-1, err, out_verdict, out_evidence);
    bool over = amount > b->remaining;
    toulmin_value_release(v);
    return verdict(over ? -1 : 1, NULL, out_verdict, out_evidence);
}

/* IsUrgent: request-metadata["urgent"]이 true면 +1(키 없음·bool 아님은 -1). */
toulmin_status tangostd_approve_is_urgent(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                          void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *meta = NULL;
    toulmin_error *err = toulmin_arg(ctx, specs, n_specs, "request-metadata", TOULMIN_VALUE_MAP, &meta);
    if (err) return verdict(-1, err, out_verdict, out_evidence);
    toulmin_value *u = NULL;
    bool urgent = toulmin_value_map_get(meta, "urgent", &u) && toulmin_value_kind_of(u) == TOULMIN_VALUE_BOOL &&
                  toulmin_value_as_bool(u);
    toulmin_value_release(meta);
    return verdict(urgent ? 1 : -1, NULL, out_verdict, out_evidence);
}
