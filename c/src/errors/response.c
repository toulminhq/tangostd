#define _POSIX_C_SOURCE 200809L
#include <tangstd/errors.h>

#include <stdlib.h>

#include "../internal/internal.h"

tangine_error *tangstd_errors_response(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    int64_t code;
    tangine_error *err = tangstd__arg_int(ctx, specs, n_specs, "code", &code);
    if (err) return err;
    char *message;
    err = tangstd__arg_string(ctx, specs, n_specs, "message", &message);
    if (err) return err;
    tangstd_service_error *se = tangstd_errors_new((int)code, "", message);
    free(message);
    return se ? &se->base : tangine_errorf("out of memory");
}
