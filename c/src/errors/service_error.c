#define _POSIX_C_SOURCE 200809L
#include <tangostd/errors.h>

#include <stdlib.h>
#include <string.h>

static void service_error_destroy(toulmin_error *self) {
    tangostd_service_error *se = (tangostd_service_error *)self;
    free(se->code);
    toulmin_value_release(se->details);
}

tangostd_service_error *tangostd_errors_wrap(int status, const char *code, const char *message, toulmin_error *cause) {
    tangostd_service_error *se = calloc(1, sizeof *se);
    char *c = strdup(code ? code : "");
    char *m = strdup(message ? message : "");
    if (!se || !c || !m) {
        free(se); free(c); free(m);
        toulmin_error_free(cause);
        return NULL;
    }
    se->base.type = TANGOSTD_SERVICE_ERROR_TYPE;
    se->base.message = m;
    se->base.cause = cause;
    se->base.destroy = service_error_destroy;
    se->status = status;
    se->code = c;
    return se;
}

tangostd_service_error *tangostd_errors_new(int status, const char *code, const char *message) {
    return tangostd_errors_wrap(status, code, message, NULL);
}

tangostd_service_error *tangostd_errors_with_details(tangostd_service_error *err, toulmin_value *details) {
    if (!err) {
        toulmin_value_release(details);
        return NULL;
    }
    toulmin_value_release(err->details);
    err->details = details;
    return err;
}

tangostd_service_error *tangostd_errors_as_service_error(toulmin_error *err) {
    return (tangostd_service_error *)toulmin_error_as(err, TANGOSTD_SERVICE_ERROR_TYPE);
}
