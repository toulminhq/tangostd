#define _POSIX_C_SOURCE 200809L
#include "google_internal.h"
#include "../internal/internal.h"

#include <tangstd/errors.h>

#include <stdlib.h>

tangine_error *tangstd_google_validate_claims(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                               void *user_data) {
    (void)user_data;
    tangine_value *info = NULL;
    tangine_error *e = tangine_arg(ctx, specs, n_specs, "tokeninfo", TANGINE_VALUE_MAP, &info);
    if (e) return e;
    char *env_name = NULL;
    e = tangstd__arg_string(ctx, specs, n_specs, "client-id-env", &env_name);
    if (e) {
        tangine_value_release(info);
        return e;
    }
    char *client_id = tangstd__google_trim_space(getenv(env_name));
    free(env_name);
    tangine_value *identity = NULL;
    e = client_id ? tangstd__google_check_claims(info, client_id, &identity) : tangine_errorf("out of memory");
    free(client_id);
    tangine_value_release(info);
    if (e) return &tangstd_errors_wrap(401, "", "", e)->base;
    return tangine_specs_set(ctx, specs, n_specs, "google", identity);
}
