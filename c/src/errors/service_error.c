#define _POSIX_C_SOURCE 200809L
#include <tangstd/errors.h>

#include <stdlib.h>
#include <string.h>

static void service_error_destroy(tangine_error *self) {
    tangstd_service_error *se = (tangstd_service_error *)self;
    free(se->code);
    tangine_value_release(se->details);
}

tangstd_service_error *tangstd_errors_wrap(int status, const char *code, const char *message, tangine_error *cause) {
    tangstd_service_error *se = calloc(1, sizeof *se);
    char *c = strdup(code ? code : "");
    char *m = strdup(message ? message : "");
    if (!se || !c || !m) {
        free(se); free(c); free(m);
        tangine_error_free(cause);
        return NULL;
    }
    se->base.type = TANGSTD_SERVICE_ERROR_TYPE;
    se->base.message = m;
    se->base.cause = cause;
    se->base.destroy = service_error_destroy;
    se->status = status;
    se->code = c;
    return se;
}

tangstd_service_error *tangstd_errors_new(int status, const char *code, const char *message) {
    return tangstd_errors_wrap(status, code, message, NULL);
}

tangstd_service_error *tangstd_errors_with_details(tangstd_service_error *err, tangine_value *details) {
    if (!err) {
        tangine_value_release(details);
        return NULL;
    }
    tangine_value_release(err->details);
    err->details = details;
    return err;
}

tangstd_service_error *tangstd_errors_as_service_error(tangine_error *err) {
    return (tangstd_service_error *)tangine_error_as(err, TANGSTD_SERVICE_ERROR_TYPE);
}
