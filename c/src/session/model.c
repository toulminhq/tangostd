#define _POSIX_C_SOURCE 200809L
#include "session_internal.h"

#include <stddef.h>

/* Go default_model.go / require_model.go */
static tangstd_session_model *default_model;

void tangstd_session_init(tangstd_session_model *model) { default_model = model; }

tangstd_session_model *tangstd__session_require_model(tangine_error **err) {
    if (default_model == NULL) {
        *err = tangine_errorf("session: model not configured (call session.Init first)");
        return NULL;
    }
    *err = NULL;
    return default_model;
}
