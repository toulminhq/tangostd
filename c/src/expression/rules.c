#define _POSIX_C_SOURCE 200809L
#include "expression_internal.h"

/* Go equals.go, is_in.go … 의 rule 함수. 모두 judge에 연산자·우변 이름·부정 여부를 넘긴다. */

/* IsEmpty: "is empty" — value가 없거나 nil이거나 %v 꼴이 ""이면 +1. */
toulmin_status tangostd_expression_is_empty(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *ev = NULL;
    *out_verdict = tangostd__expression_judge(ctx, specs, n_specs, "is empty", NULL, false, &ev);
    *out_evidence = ev;
    return TOULMIN_OK;
}

/* IsNotEmpty: "is not empty" — value가 있고 비어 있지 않으면 +1. */
toulmin_status tangostd_expression_is_not_empty(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *ev = NULL;
    *out_verdict = tangostd__expression_judge(ctx, specs, n_specs, "is not empty", NULL, false, &ev);
    *out_evidence = ev;
    return TOULMIN_OK;
}

/* Equals: "equals" — value가 있고 %v 꼴이 target과 같으면 +1. */
toulmin_status tangostd_expression_equals(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *ev = NULL;
    *out_verdict = tangostd__expression_judge(ctx, specs, n_specs, "equals", "target", false, &ev);
    *out_evidence = ev;
    return TOULMIN_OK;
}

/* NotEquals: Equals의 부정(값 없음은 +1). */
toulmin_status tangostd_expression_not_equals(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *ev = NULL;
    *out_verdict = tangostd__expression_judge(ctx, specs, n_specs, "equals", "target", true, &ev);
    *out_evidence = ev;
    return TOULMIN_OK;
}

/* EqualsIgnoreCase: Equals를 strings.EqualFold로. */
toulmin_status tangostd_expression_equals_ignore_case(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *ev = NULL;
    *out_verdict = tangostd__expression_judge(ctx, specs, n_specs, "equals ignoring case", "target", false, &ev);
    *out_evidence = ev;
    return TOULMIN_OK;
}

/* NotEqualsIgnoreCase: EqualsIgnoreCase의 부정. */
toulmin_status tangostd_expression_not_equals_ignore_case(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *ev = NULL;
    *out_verdict = tangostd__expression_judge(ctx, specs, n_specs, "equals ignoring case", "target", true, &ev);
    *out_evidence = ev;
    return TOULMIN_OK;
}

/* IsIn: "is in" — value가 list의 항목이면 +1. */
toulmin_status tangostd_expression_is_in(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *ev = NULL;
    *out_verdict = tangostd__expression_judge(ctx, specs, n_specs, "is in", "list", false, &ev);
    *out_evidence = ev;
    return TOULMIN_OK;
}

/* IsNotIn: IsIn의 부정(값 없음은 +1). */
toulmin_status tangostd_expression_is_not_in(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *ev = NULL;
    *out_verdict = tangostd__expression_judge(ctx, specs, n_specs, "is in", "list", true, &ev);
    *out_evidence = ev;
    return TOULMIN_OK;
}

/* IsGreaterThan: value > target. */
toulmin_status tangostd_expression_is_greater_than(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *ev = NULL;
    *out_verdict = tangostd__expression_judge(ctx, specs, n_specs, "is greater than", "target", false, &ev);
    *out_evidence = ev;
    return TOULMIN_OK;
}

/* IsNotGreaterThan: IsGreaterThan의 부정. */
toulmin_status tangostd_expression_is_not_greater_than(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *ev = NULL;
    *out_verdict = tangostd__expression_judge(ctx, specs, n_specs, "is greater than", "target", true, &ev);
    *out_evidence = ev;
    return TOULMIN_OK;
}

/* IsLessThan: value < target. */
toulmin_status tangostd_expression_is_less_than(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *ev = NULL;
    *out_verdict = tangostd__expression_judge(ctx, specs, n_specs, "is less than", "target", false, &ev);
    *out_evidence = ev;
    return TOULMIN_OK;
}

/* IsNotLessThan: IsLessThan의 부정. */
toulmin_status tangostd_expression_is_not_less_than(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *ev = NULL;
    *out_verdict = tangostd__expression_judge(ctx, specs, n_specs, "is less than", "target", true, &ev);
    *out_evidence = ev;
    return TOULMIN_OK;
}

/* IsAtLeast: value >= target. */
toulmin_status tangostd_expression_is_at_least(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *ev = NULL;
    *out_verdict = tangostd__expression_judge(ctx, specs, n_specs, "is at least", "target", false, &ev);
    *out_evidence = ev;
    return TOULMIN_OK;
}

/* IsNotAtLeast: IsAtLeast의 부정. */
toulmin_status tangostd_expression_is_not_at_least(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *ev = NULL;
    *out_verdict = tangostd__expression_judge(ctx, specs, n_specs, "is at least", "target", true, &ev);
    *out_evidence = ev;
    return TOULMIN_OK;
}

/* IsAtMost: value <= target. */
toulmin_status tangostd_expression_is_at_most(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *ev = NULL;
    *out_verdict = tangostd__expression_judge(ctx, specs, n_specs, "is at most", "target", false, &ev);
    *out_evidence = ev;
    return TOULMIN_OK;
}

/* IsNotAtMost: IsAtMost의 부정. */
toulmin_status tangostd_expression_is_not_at_most(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *ev = NULL;
    *out_verdict = tangostd__expression_judge(ctx, specs, n_specs, "is at most", "target", true, &ev);
    *out_evidence = ev;
    return TOULMIN_OK;
}

/* IsTrue: tango의 맨 불리언 조건(`x` equals "true") — %v 꼴이 정확히 "true"이면 +1. 값 없음은 -1. */
toulmin_status tangostd_expression_is_true(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *lhs = NULL, *ev = NULL;
    bool ok = toulmin_specs_get(ctx, specs, n_specs, "value", &lhs);
    toulmin_value *t = toulmin_value_string("true");
    *out_verdict = tangostd__expression_decide("equals", lhs, ok, t, true, false, &ev);
    toulmin_value_release(t);
    toulmin_value_release(lhs);
    *out_evidence = ev;
    return TOULMIN_OK;
}

/* IsNotTrue: IsTrue의 부정 — 값 없음은 +1. */
toulmin_status tangostd_expression_is_not_true(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *lhs = NULL, *ev = NULL;
    bool ok = toulmin_specs_get(ctx, specs, n_specs, "value", &lhs);
    toulmin_value *t = toulmin_value_string("true");
    *out_verdict = tangostd__expression_decide("equals", lhs, ok, t, true, true, &ev);
    toulmin_value_release(t);
    toulmin_value_release(lhs);
    *out_evidence = ev;
    return TOULMIN_OK;
}

