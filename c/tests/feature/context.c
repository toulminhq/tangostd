#define _POSIX_C_SOURCE 200809L
#include "../../src/feature/feature_internal.h"

#include <stdlib.h>
#include "../../src/internal/internal.h"
#include <string.h>


static bool ctx_set(tangine_context *ctx, const char *key, tangine_value *v) {
    if (!v) return false;
    ctx->set(ctx, key, v);
    return true;
}

static tangine_value *or_nil(tangine_value *v) { return v ? tangine_value_retain(v) : tangine_value_nil(); }

tangine_context *tangstd__feature_build_feature_context(const char *name, const tangstd_feature_user_context *uc) {
    static const tangstd_feature_user_context zero = {0};
    if (!uc) uc = &zero;
    tangine_context *ctx = tangine_map_context_create();
    if (!ctx) return NULL;
    tangine_map_context_set_value_destructor(ctx, tangine_value_release);
    bool ok = ctx_set(ctx, "featureName", tangine_value_string(name)) &&
              ctx_set(ctx, "user", or_nil(uc->user)) &&
              ctx_set(ctx, "id", tangine_value_string(uc->id)) &&
              ctx_set(ctx, "region", tangine_value_string(uc->region)) &&
              ctx_set(ctx, "attributes", or_nil(uc->attributes));
    if (!ok) {
        tangine_map_context_destroy(ctx);
        return NULL;
    }
    return ctx;
}
