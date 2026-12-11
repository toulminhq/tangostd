#define _POSIX_C_SOURCE 200809L
#include "cache_internal.h"

#include <stddef.h>

/* Go default_model.go / require_model.go */
static tangostd_cache_model *default_model;

void tangostd_cache_init(tangostd_cache_model *model) { default_model = model; }

tangostd_cache_model *tangostd__cache_require_model(toulmin_error **err) {
    if (default_model == NULL) {
        *err = toulmin_errorf("cache: model not configured (call cache.Init first)");
        return NULL;
    }
    *err = NULL;
    return default_model;
}
