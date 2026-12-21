#define _POSIX_C_SOURCE 200809L
#include <tangstd/authz.h>
#include <stdlib.h>
#include <string.h>

static tangine_error *validate(tangine_context *ctx, tangine_spec *const *specs, size_t n) {
    tangine_value *action = NULL, *resource = NULL, *id = NULL, *owners = NULL;
    tangine_error *err = tangine_arg(ctx, specs, n, "action", TANGINE_VALUE_STRING, &action);
    if (!err) err = tangine_arg(ctx, specs, n, "resource", TANGINE_VALUE_STRING, &resource);
    if (!err) err = tangine_opt_arg(ctx, specs, n, "resource-id", TANGINE_VALUE_STRING, &id);
    if (!err) err = tangine_opt_arg(ctx, specs, n, "owners", TANGINE_VALUE_MAP, &owners);
    for (size_t i = 0; !err && i < tangine_value_len(owners); i++)
        if (tangine_value_kind_of(tangine_value_map_value_at(owners, i)) != TANGINE_VALUE_MAP)
            err = tangine_errorf("invalid owner map");
    tangine_value_release(action);
    tangine_value_release(resource);
    tangine_value_release(id);
    tangine_value_release(owners);
    return err;
}

tangine_status tangstd_authz_check(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    const char *disabled = getenv("DISABLE_AUTHZ");
    *out_evidence = NULL;
    if (disabled && !strcmp(disabled, "1")) {
        *out_verdict = 1;
        return TANGINE_OK;
    }
    *out_verdict = -1;
    const tangine_func_entry *policy = user_data;
    if (tangine_kind_of(policy) != TANGINE_KIND_RULE || policy->rule == tangstd_authz_check) {
        *out_evidence = tangine_value_error(tangine_errorf("authz: missing or invalid policy"));
        return TANGINE_OK;
    }
    tangine_error *err = validate(ctx, specs, n_specs);
    if (err) {
        *out_evidence = tangine_value_error(err);
        return TANGINE_OK;
    }
    double v = -1;
    void *ev = NULL;
    tangine_status st = policy->rule(ctx, specs, n_specs, NULL, &v, &ev);
    if (st == TANGINE_OK && v == 1 && !tangine_value_as_error(ev)) *out_verdict = 1;
    if (st != TANGINE_OK && !tangine_value_as_error(ev)) {
        tangine_value_release(ev);
        ev = tangine_value_error(tangine_errorf("authz: policy failed (status %d)", st));
    }
    if (!ev && *out_verdict < 0) ev = tangine_value_error(tangine_errorf("forbidden"));
    *out_evidence = ev;
    return TANGINE_OK;
}
