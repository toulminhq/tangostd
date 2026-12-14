#define _POSIX_C_SOURCE 200809L
#include <tangostd/authz.h>
#include <stdlib.h>
#include <string.h>

static toulmin_error *validate(toulmin_context *ctx, toulmin_spec *const *specs, size_t n) {
    toulmin_value *action = NULL, *resource = NULL, *id = NULL, *owners = NULL;
    toulmin_error *err = toulmin_arg(ctx, specs, n, "action", TOULMIN_VALUE_STRING, &action);
    if (!err) err = toulmin_arg(ctx, specs, n, "resource", TOULMIN_VALUE_STRING, &resource);
    if (!err) err = toulmin_opt_arg(ctx, specs, n, "resource-id", TOULMIN_VALUE_STRING, &id);
    if (!err) err = toulmin_opt_arg(ctx, specs, n, "owners", TOULMIN_VALUE_MAP, &owners);
    for (size_t i = 0; !err && i < toulmin_value_len(owners); i++)
        if (toulmin_value_kind_of(toulmin_value_map_value_at(owners, i)) != TOULMIN_VALUE_MAP)
            err = toulmin_errorf("invalid owner map");
    toulmin_value_release(action);
    toulmin_value_release(resource);
    toulmin_value_release(id);
    toulmin_value_release(owners);
    return err;
}

toulmin_status tangostd_authz_check(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    const char *disabled = getenv("DISABLE_AUTHZ");
    *out_evidence = NULL;
    if (disabled && !strcmp(disabled, "1")) {
        *out_verdict = 1;
        return TOULMIN_OK;
    }
    *out_verdict = -1;
    const toulmin_func_entry *policy = user_data;
    if (toulmin_kind_of(policy) != TOULMIN_KIND_RULE || policy->rule == tangostd_authz_check) {
        *out_evidence = toulmin_value_error(toulmin_errorf("authz: missing or invalid policy"));
        return TOULMIN_OK;
    }
    toulmin_error *err = validate(ctx, specs, n_specs);
    if (err) {
        *out_evidence = toulmin_value_error(err);
        return TOULMIN_OK;
    }
    double v = -1;
    void *ev = NULL;
    toulmin_status st = policy->rule(ctx, specs, n_specs, NULL, &v, &ev);
    if (st == TOULMIN_OK && v == 1 && !toulmin_value_as_error(ev)) *out_verdict = 1;
    if (st != TOULMIN_OK && !toulmin_value_as_error(ev)) {
        toulmin_value_release(ev);
        ev = toulmin_value_error(toulmin_errorf("authz: policy failed (status %d)", st));
    }
    if (!ev && *out_verdict < 0) ev = toulmin_value_error(toulmin_errorf("forbidden"));
    *out_evidence = ev;
    return TOULMIN_OK;
}
