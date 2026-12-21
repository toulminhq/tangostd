#define _POSIX_C_SOURCE 200809L
#include "approve_internal.h"

#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"

/* --- ApproverSpec --- */

static const char *approver_name(const tangine_spec *s) {
    (void)s;
    return "ApproverSpec";
}
static tangine_status approver_validate(const tangine_spec *s) {
    (void)s;
    return TANGINE_OK;
}
static const char *approver_id(const tangine_spec *s) {
    return ((const tangstd_approve_approver_spec *)s->data)->id;
}

tangine_status tangstd_approve_approver_spec_init(tangstd_approve_approver_spec *s, const char *role, int level) {
    if (!s) return TANGINE_ERR_INVALID_ARG;
    memset(s, 0, sizeof *s);
    s->base.name = approver_name;
    s->base.validate = approver_validate;
    s->base.id = approver_id;
    s->base.data = s;
    s->level = level;
    s->role = strdup(role ? role : "");
    /* Go ruleID: SpecName + json.Marshal(spec) — 필드 선언 순서 Role, Level */
    tangstd__buf b = {0};
    tangstd__buf_puts(&b, "ApproverSpec{\"Role\":");
    if (s->role) tangstd__json_string(&b, s->role, strlen(s->role));
    tangstd__buf_printf(&b, ",\"Level\":%d}", level);
    s->id = tangstd__buf_take(&b);
    if (!s->role || !s->id) {
        tangstd_approve_approver_spec_clear(s);
        return TANGINE_ERR_NOMEM;
    }
    return TANGINE_OK;
}

void tangstd_approve_approver_spec_clear(tangstd_approve_approver_spec *s) {
    if (!s) return;
    free(s->role);
    free(s->id);
    s->role = NULL;
    s->id = NULL;
}

const char *tangstd_approve_approver_spec_spec_name(const tangstd_approve_approver_spec *s) {
    (void)s;
    return "ApproverSpec";
}

tangine_error *tangstd_approve_approver_spec_validate(const tangstd_approve_approver_spec *s) {
    (void)s;
    return NULL;
}

const tangstd_approve_approver_spec *tangstd__approve_find_approver_spec(tangine_spec *const *specs, size_t n) {
    tangine_spec *s = tangine_find_spec(specs, n, "ApproverSpec");
    return (s && s->name == approver_name) ? s->data : NULL;
}

/* --- ThresholdSpec --- */

static const char *threshold_name(const tangine_spec *s) {
    (void)s;
    return "ThresholdSpec";
}
static tangine_status threshold_validate(const tangine_spec *s) {
    return ((const tangstd_approve_threshold_spec *)s->data)->max <= 0 ? TANGINE_ERR_INVALID_ARG : TANGINE_OK;
}
static const char *threshold_id(const tangine_spec *s) {
    return ((const tangstd_approve_threshold_spec *)s->data)->id;
}

tangine_status tangstd_approve_threshold_spec_init(tangstd_approve_threshold_spec *s, double max) {
    if (!s) return TANGINE_ERR_INVALID_ARG;
    memset(s, 0, sizeof *s);
    s->base.name = threshold_name;
    s->base.validate = threshold_validate;
    s->base.id = threshold_id;
    s->base.data = s;
    s->max = max;
    /* Go ruleID: SpecName + json.Marshal(spec) = ThresholdSpec{"Max":…} (NaN·무한은 Marshal 실패 → %+v) */
    tangstd__buf b = {0};
    tangine_value *v = tangine_value_float(max);
    tangstd__buf_puts(&b, "ThresholdSpec{\"Max\":");
    tangine_error *e = v ? tangstd__json_encode(&b, v, NULL) : tangine_errorf("out of memory");
    tangine_value_release(v);
    tangstd__buf_puts(&b, "}");
    if (e) {
        tangine_error_free(e);
        tangstd__buf_free(&b);
        tangstd__buf_puts(&b, "ThresholdSpec&{Max:");
        tangstd__fmt_float(&b, max, 'g');
        tangstd__buf_puts(&b, "}");
    }
    s->id = tangstd__buf_take(&b);
    return s->id ? TANGINE_OK : TANGINE_ERR_NOMEM;
}

void tangstd_approve_threshold_spec_clear(tangstd_approve_threshold_spec *s) {
    if (!s) return;
    free(s->id);
    s->id = NULL;
}

const char *tangstd_approve_threshold_spec_spec_name(const tangstd_approve_threshold_spec *s) {
    (void)s;
    return "ThresholdSpec";
}

tangine_error *tangstd_approve_threshold_spec_validate(const tangstd_approve_threshold_spec *s) {
    if (!s || s->max <= 0) return tangine_errorf("ThresholdSpec: max must be positive");
    return NULL;
}

const tangstd_approve_threshold_spec *tangstd__approve_find_threshold_spec(tangine_spec *const *specs, size_t n) {
    tangine_spec *s = tangine_find_spec(specs, n, "ThresholdSpec");
    return (s && s->name == threshold_name) ? s->data : NULL;
}
