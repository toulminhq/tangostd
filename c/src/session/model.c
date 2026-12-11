#define _POSIX_C_SOURCE 200809L
#include "session_internal.h"

#include <stddef.h>

/* Go default_model.go / require_model.go */
static tangostd_session_model *default_model;

void tangostd_session_init(tangostd_session_model *model) { default_model = model; }

tangostd_session_model *tangostd__session_require_model(toulmin_error **err) {
    if (default_model == NULL) {
        *err = toulmin_errorf("session: model not configured (call session.Init first)");
        return NULL;
    }
    *err = NULL;
    return default_model;
}
