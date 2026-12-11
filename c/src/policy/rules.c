#define _POSIX_C_SOURCE 200809L
#include "policy_internal.h"

#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"

/* 규칙 결과: verdict와 근거(입력 오류면 오류 값, 아니면 NULL). 오류는 가져간다. */
static toulmin_status verdict(double v, toulmin_error *err, double *out_verdict, void **out_evidence) {
    *out_verdict = v;
    *out_evidence = err ? toulmin_value_error(err) : NULL;
    return TOULMIN_OK;
}

/* OptArg[map[string]string]: MAP이고 값이 모두 문자열이어야 한다. 없거나 nil이면 *out = NULL. */
static toulmin_error *opt_string_map(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name,
                                     toulmin_value **out) {
    toulmin_error *e = toulmin_opt_arg(ctx, specs, n, name, TOULMIN_VALUE_ANY, out);
    if (e || !*out) return e;
    bool ok = toulmin_value_kind_of(*out) == TOULMIN_VALUE_MAP;
    for (size_t i = 0; ok && i < toulmin_value_len(*out); i++)
        ok = toulmin_value_kind_of(toulmin_value_map_value_at(*out, i)) == TOULMIN_VALUE_STRING;
    if (ok) return NULL;
    e = toulmin_errorf("toulmin: input \"%s\": want map[string]string, got %s", name, toulmin_value_type_name(*out));
    toulmin_value_release(*out);
    *out = NULL;
    return e;
}

/* user 입력이 없거나 nil인가(specs.Get + isNilValue) */
static bool user_is_nil(toulmin_context *ctx, toulmin_spec *const *specs, size_t n) {
    toulmin_value *user = NULL;
    toulmin_specs_get(ctx, specs, n, "user", &user);
    bool nil = tangostd__policy_is_nil_value(user);
    toulmin_value_release(user);
    return nil;
}

toulmin_status tangostd_policy_has_header(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                          void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    char *name = NULL;
    const tangostd_policy_header_spec *hs = tangostd__policy_find_header_spec(specs, n_specs);
    if (hs) {
        name = strdup(hs->header);
        if (!name) return verdict(-1, toulmin_errorf("out of memory"), out_verdict, out_evidence);
    } else {
        toulmin_error *e = tangostd__arg_string(ctx, specs, n_specs, "header", &name);
        if (e) return verdict(-1, e, out_verdict, out_evidence);
    }
    toulmin_value *headers = NULL;
    toulmin_error *e = opt_string_map(ctx, specs, n_specs, "headers", &headers);
    if (e) {
        free(name);
        return verdict(-1, e, out_verdict, out_evidence);
    }
    toulmin_value *h = NULL;
    size_t len = 0;
    bool present = headers && toulmin_value_map_get(headers, name, &h) && toulmin_value_as_string(h, &len) && len > 0;
    toulmin_value_release(headers);
    free(name);
    return verdict(present ? 1 : -1, NULL, out_verdict, out_evidence);
}

toulmin_status tangostd_policy_is_authenticated(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    return verdict(user_is_nil(ctx, specs, n_specs) ? -1 : 1, NULL, out_verdict, out_evidence);
}

toulmin_status tangostd_policy_is_ip_in_list(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                             void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    const tangostd_policy_ip_list_spec *ls = tangostd__policy_find_ip_list_spec(specs, n_specs);
    toulmin_value *list = NULL;
    if (!ls) {
        toulmin_error *e = tangostd__arg_strings(ctx, specs, n_specs, "list", &list);
        if (e) return verdict(-1, e, out_verdict, out_evidence);
    }
    char *client_ip = NULL;
    toulmin_error *e = tangostd__arg_string(ctx, specs, n_specs, "client-ip", &client_ip);
    if (e) {
        toulmin_value_release(list);
        return verdict(-1, e, out_verdict, out_evidence);
    }
    bool found = false;
    size_t n = ls ? ls->n_list : toulmin_value_len(list);
    for (size_t i = 0; !found && i < n; i++) {
        const char *ip = ls ? ls->list[i] : toulmin_value_as_string(toulmin_value_list_at(list, i), NULL);
        found = tangostd__policy_same_ip(ip, client_ip);
    }
    toulmin_value_release(list);
    free(client_ip);
    return verdict(found ? 1 : -1, NULL, out_verdict, out_evidence);
}

/* 두 scalarForm이 같은가(a가 비어 있으면 같지 않다) */
static bool same_scalar(const char *a, size_t na, const char *b, size_t nb) {
    return na > 0 && na == nb && memcmp(a, b, na) == 0;
}

toulmin_status tangostd_policy_is_in_role(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                          void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    if (user_is_nil(ctx, specs, n_specs)) return verdict(-1, NULL, out_verdict, out_evidence);
    char *user_role = NULL;
    size_t n_user_role = 0;
    toulmin_error *e = tangostd__policy_scalar_arg(ctx, specs, n_specs, "user-role", &user_role, &n_user_role);
    if (e) return verdict(-1, e, out_verdict, out_evidence);
    char *want = NULL;
    size_t n_want = 0;
    const tangostd_policy_role_spec *rs = tangostd__policy_find_role_spec(specs, n_specs);
    if (rs) {
        want = strdup(rs->role);
        n_want = want ? strlen(want) : 0;
        if (!want) e = toulmin_errorf("out of memory");
    } else {
        e = tangostd__policy_scalar_arg(ctx, specs, n_specs, "role", &want, &n_want);
    }
    if (e) {
        free(user_role);
        return verdict(-1, e, out_verdict, out_evidence);
    }
    bool match = same_scalar(user_role, n_user_role, want, n_want);
    free(user_role);
    free(want);
    return verdict(match ? 1 : -1, NULL, out_verdict, out_evidence);
}

toulmin_status tangostd_policy_is_owner(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    if (user_is_nil(ctx, specs, n_specs)) return verdict(-1, NULL, out_verdict, out_evidence);
    char *user_id = NULL;
    size_t n_user_id = 0;
    toulmin_error *e = tangostd__policy_scalar_arg(ctx, specs, n_specs, "user-id", &user_id, &n_user_id);
    if (e) return verdict(-1, e, out_verdict, out_evidence);
    char *owner = NULL;
    size_t n_owner = 0;
    e = tangostd__policy_scalar_arg(ctx, specs, n_specs, "resource-owner", &owner, &n_owner);
    if (e) {
        free(user_id);
        return verdict(-1, e, out_verdict, out_evidence);
    }
    bool match = same_scalar(user_id, n_user_id, owner, n_owner);
    free(user_id);
    free(owner);
    return verdict(match ? 1 : -1, NULL, out_verdict, out_evidence);
}

toulmin_status tangostd_policy_is_rate_limited(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                               void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *lv = NULL;
    toulmin_error *e = tangostd__opt_ptr(ctx, specs, n_specs, "rate-limiter", TANGOSTD_POLICY_RATE_LIMITER_TYPE, &lv);
    if (e) return verdict(-1, e, out_verdict, out_evidence);
    const tangostd_policy_rate_limiter *limiter = lv ? toulmin_value_ptr_data(lv) : NULL;
    if (!limiter) {
        toulmin_value_release(lv);
        return verdict(-1, NULL, out_verdict, out_evidence);
    }
    char *client_ip = NULL;
    e = tangostd__arg_string(ctx, specs, n_specs, "client-ip", &client_ip);
    if (e) {
        toulmin_value_release(lv);
        return verdict(-1, e, out_verdict, out_evidence);
    }
    bool limited = limiter->is_limited(limiter->self, client_ip);
    free(client_ip);
    toulmin_value_release(lv);
    return verdict(limited ? 1 : -1, NULL, out_verdict, out_evidence);
}
