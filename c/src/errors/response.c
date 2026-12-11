#define _POSIX_C_SOURCE 200809L
#include <tangostd/errors.h>

#include <stdlib.h>

#include "../internal/internal.h"

toulmin_error *tangostd_errors_response(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    int64_t code;
    toulmin_error *err = tangostd__arg_int(ctx, specs, n_specs, "code", &code);
    if (err) return err;
    char *message;
    err = tangostd__arg_string(ctx, specs, n_specs, "message", &message);
    if (err) return err;
    tangostd_service_error *se = tangostd_errors_new((int)code, "", message);
    free(message);
    return se ? &se->base : toulmin_errorf("out of memory");
}
