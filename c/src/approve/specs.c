#define _POSIX_C_SOURCE 200809L
#include "approve_internal.h"

#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"

/* --- ApproverSpec --- */

static const char *approver_name(const toulmin_spec *s) {
    (void)s;
    return "ApproverSpec";
}
static toulmin_status approver_validate(const toulmin_spec *s) {
    (void)s;
    return TOULMIN_OK;
}
static const char *approver_id(const toulmin_spec *s) {
    return ((const tangostd_approve_approver_spec *)s->data)->id;
}

toulmin_status tangostd_approve_approver_spec_init(tangostd_approve_approver_spec *s, const char *role, int level) {
    if (!s) return TOULMIN_ERR_INVALID_ARG;
    memset(s, 0, sizeof *s);
    s->base.name = approver_name;
    s->base.validate = approver_validate;
    s->base.id = approver_id;
    s->base.data = s;
    s->level = level;
    s->role = strdup(role ? role : "");
    /* Go ruleID: SpecName + json.Marshal(spec) — 필드 선언 순서 Role, Level */
    tangostd__buf b = {0};
    tangostd__buf_puts(&b, "ApproverSpec{\"Role\":");
    if (s->role) tangostd__json_string(&b, s->role, strlen(s->role));
    tangostd__buf_printf(&b, ",\"Level\":%d}", level);
    s->id = tangostd__buf_take(&b);
    if (!s->role || !s->id) {
        tangostd_approve_approver_spec_clear(s);
        return TOULMIN_ERR_NOMEM;
    }
    return TOULMIN_OK;
}

void tangostd_approve_approver_spec_clear(tangostd_approve_approver_spec *s) {
    if (!s) return;
    free(s->role);
    free(s->id);
    s->role = NULL;
    s->id = NULL;
}

const char *tangostd_approve_approver_spec_spec_name(const tangostd_approve_approver_spec *s) {
    (void)s;
    return "ApproverSpec";
}

toulmin_error *tangostd_approve_approver_spec_validate(const tangostd_approve_approver_spec *s) {
    (void)s;
    return NULL;
}

const tangostd_approve_approver_spec *tangostd__approve_find_approver_spec(toulmin_spec *const *specs, size_t n) {
    toulmin_spec *s = toulmin_find_spec(specs, n, "ApproverSpec");
    return (s && s->name == approver_name) ? s->data : NULL;
}

/* --- ThresholdSpec --- */

static const char *threshold_name(const toulmin_spec *s) {
    (void)s;
    return "ThresholdSpec";
}
static toulmin_status threshold_validate(const toulmin_spec *s) {
    return ((const tangostd_approve_threshold_spec *)s->data)->max <= 0 ? TOULMIN_ERR_INVALID_ARG : TOULMIN_OK;
}
static const char *threshold_id(const toulmin_spec *s) {
    return ((const tangostd_approve_threshold_spec *)s->data)->id;
}

toulmin_status tangostd_approve_threshold_spec_init(tangostd_approve_threshold_spec *s, double max) {
    if (!s) return TOULMIN_ERR_INVALID_ARG;
    memset(s, 0, sizeof *s);
    s->base.name = threshold_name;
    s->base.validate = threshold_validate;
    s->base.id = threshold_id;
    s->base.data = s;
    s->max = max;
    /* Go ruleID: SpecName + json.Marshal(spec) = ThresholdSpec{"Max":…} (NaN·무한은 Marshal 실패 → %+v) */
    tangostd__buf b = {0};
    toulmin_value *v = toulmin_value_float(max);
    tangostd__buf_puts(&b, "ThresholdSpec{\"Max\":");
    toulmin_error *e = v ? tangostd__json_encode(&b, v, NULL) : toulmin_errorf("out of memory");
    toulmin_value_release(v);
    tangostd__buf_puts(&b, "}");
    if (e) {
        toulmin_error_free(e);
        tangostd__buf_free(&b);
        tangostd__buf_puts(&b, "ThresholdSpec&{Max:");
        tangostd__fmt_float(&b, max, 'g');
        tangostd__buf_puts(&b, "}");
    }
    s->id = tangostd__buf_take(&b);
    return s->id ? TOULMIN_OK : TOULMIN_ERR_NOMEM;
}

void tangostd_approve_threshold_spec_clear(tangostd_approve_threshold_spec *s) {
    if (!s) return;
    free(s->id);
    s->id = NULL;
}

const char *tangostd_approve_threshold_spec_spec_name(const tangostd_approve_threshold_spec *s) {
    (void)s;
    return "ThresholdSpec";
}

toulmin_error *tangostd_approve_threshold_spec_validate(const tangostd_approve_threshold_spec *s) {
    if (!s || s->max <= 0) return toulmin_errorf("ThresholdSpec: max must be positive");
    return NULL;
}

const tangostd_approve_threshold_spec *tangostd__approve_find_threshold_spec(toulmin_spec *const *specs, size_t n) {
    toulmin_spec *s = toulmin_find_spec(specs, n, "ThresholdSpec");
    return (s && s->name == threshold_name) ? s->data : NULL;
}
