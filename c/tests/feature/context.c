#define _POSIX_C_SOURCE 200809L
#include "../../src/feature/feature_internal.h"

#include <stdlib.h>
#include "../../src/internal/internal.h"
#include <string.h>


static bool ctx_set(toulmin_context *ctx, const char *key, toulmin_value *v) {
    if (!v) return false;
    ctx->set(ctx, key, v);
    return true;
}

static toulmin_value *or_nil(toulmin_value *v) { return v ? toulmin_value_retain(v) : toulmin_value_nil(); }

toulmin_context *tangostd__feature_build_feature_context(const char *name, const tangostd_feature_user_context *uc) {
    static const tangostd_feature_user_context zero = {0};
    if (!uc) uc = &zero;
    toulmin_context *ctx = toulmin_map_context_create();
    if (!ctx) return NULL;
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    bool ok = ctx_set(ctx, "featureName", toulmin_value_string(name)) &&
              ctx_set(ctx, "user", or_nil(uc->user)) &&
              ctx_set(ctx, "id", toulmin_value_string(uc->id)) &&
              ctx_set(ctx, "region", toulmin_value_string(uc->region)) &&
              ctx_set(ctx, "attributes", or_nil(uc->attributes));
    if (!ok) {
        toulmin_map_context_destroy(ctx);
        return NULL;
    }
    return ctx;
}
