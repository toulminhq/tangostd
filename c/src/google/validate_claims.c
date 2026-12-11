#define _POSIX_C_SOURCE 200809L
#include "google_internal.h"
#include "../internal/internal.h"

#include <tangostd/errors.h>

#include <stdlib.h>

toulmin_error *tangostd_google_validate_claims(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                               void *user_data) {
    (void)user_data;
    toulmin_value *info = NULL;
    toulmin_error *e = toulmin_arg(ctx, specs, n_specs, "tokeninfo", TOULMIN_VALUE_MAP, &info);
    if (e) return e;
    char *env_name = NULL;
    e = tangostd__arg_string(ctx, specs, n_specs, "client-id-env", &env_name);
    if (e) {
        toulmin_value_release(info);
        return e;
    }
    char *client_id = tangostd__google_trim_space(getenv(env_name));
    free(env_name);
    toulmin_value *identity = NULL;
    e = client_id ? tangostd__google_check_claims(info, client_id, &identity) : toulmin_errorf("out of memory");
    free(client_id);
    toulmin_value_release(info);
    if (e) return &tangostd_errors_wrap(401, "", "", e)->base;
    return toulmin_specs_set(ctx, specs, n_specs, "google", identity);
}
