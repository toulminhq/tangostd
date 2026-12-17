#define _POSIX_C_SOURCE 200809L
#include "../../src/state/state_internal.h"
#include "../../src/internal/internal.h"

#include <stdlib.h>
#include <string.h>

static toulmin_value *tangostd__state_str(const char *s) { return toulmin_value_string(s ? s : ""); }

static toulmin_value *tangostd__state_any(toulmin_value *v) {
    return v ? toulmin_value_retain(v) : toulmin_value_nil();
}

/* buildStateContext: TransitionRequest + TransitionContext → Context */
toulmin_context *tangostd__state_build_state_context(const tangostd_state_transition_request *req,
                                                     const tangostd_state_transition_context *tc) {
    toulmin_context *ctx = toulmin_map_context_create();
    if (!ctx) return NULL;
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    ctx->set(ctx, "from", tangostd__state_str(req->from));
    ctx->set(ctx, "to", tangostd__state_str(req->to));
    ctx->set(ctx, "event", tangostd__state_str(req->event));
    ctx->set(ctx, "currentState", tangostd__state_str(tc->current_state));
    ctx->set(ctx, "user", tangostd__state_any(tc->user));
    ctx->set(ctx, "resource", tangostd__state_any(tc->resource));
    ctx->set(ctx, "metadata", tangostd__state_any(tc->metadata));
    ctx->set(ctx, "userID", tangostd__state_str(tc->user_id));
    ctx->set(ctx, "resourceOwnerID", tangostd__state_str(tc->resource_owner_id));
    return ctx;
}
