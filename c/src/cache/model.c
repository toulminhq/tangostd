#define _POSIX_C_SOURCE 200809L
#include "cache_internal.h"

#include <stddef.h>

/* Go default_model.go / require_model.go */
static tangstd_cache_model *default_model;

void tangstd_cache_init(tangstd_cache_model *model) { default_model = model; }

tangstd_cache_model *tangstd__cache_require_model(tangine_error **err) {
    if (default_model == NULL) {
        *err = tangine_errorf("cache: model not configured (call cache.Init first)");
        return NULL;
    }
    *err = NULL;
    return default_model;
}
