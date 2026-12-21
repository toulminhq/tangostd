#define _POSIX_C_SOURCE 200809L
#include "../../src/state/state_internal.h"
#include "../../src/internal/internal.h"

#include <stdlib.h>
#include <string.h>

static tangine_value *tangstd__state_str(const char *s) { return tangine_value_string(s ? s : ""); }

static tangine_value *tangstd__state_any(tangine_value *v) {
    return v ? tangine_value_retain(v) : tangine_value_nil();
}

/* buildStateContext: TransitionRequest + TransitionContext → Context */
tangine_context *tangstd__state_build_state_context(const tangstd_state_transition_request *req,
                                                     const tangstd_state_transition_context *tc) {
    tangine_context *ctx = tangine_map_context_create();
    if (!ctx) return NULL;
    tangine_map_context_set_value_destructor(ctx, tangine_value_release);
    ctx->set(ctx, "from", tangstd__state_str(req->from));
    ctx->set(ctx, "to", tangstd__state_str(req->to));
    ctx->set(ctx, "event", tangstd__state_str(req->event));
    ctx->set(ctx, "currentState", tangstd__state_str(tc->current_state));
    ctx->set(ctx, "user", tangstd__state_any(tc->user));
    ctx->set(ctx, "resource", tangstd__state_any(tc->resource));
    ctx->set(ctx, "metadata", tangstd__state_any(tc->metadata));
    ctx->set(ctx, "userID", tangstd__state_str(tc->user_id));
    ctx->set(ctx, "resourceOwnerID", tangstd__state_str(tc->resource_owner_id));
    return ctx;
}
