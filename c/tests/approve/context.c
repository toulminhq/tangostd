#define _POSIX_C_SOURCE 200809L
#include "../../src/approve/approve_internal.h"

#include <stdlib.h>
#include "../../src/internal/internal.h"
#include <string.h>

/* ctx에 값을 넣는다(v를 가져간다). v가 NULL(할당 실패)이면 false. */
static bool put(toulmin_context *ctx, const char *key, toulmin_value *v) {
    if (!v) return false;
    ctx->set(ctx, key, v);
    return true;
}

/* nil 맵(Go의 typed nil map)은 빈 맵으로 담는다: Arg[map[string]any]가 오류 없이 받고 키가 없다. */
static toulmin_value *map_or_empty(toulmin_value *m) {
    return m ? toulmin_value_retain(m) : toulmin_value_map();
}

toulmin_context *tangostd__approve_build_context(const tangostd_approve_approval_request *req,
                                                 const tangostd_approve_approval_context *ac) {
    static const tangostd_approve_approval_request zero_req;
    static const tangostd_approve_approval_context zero_ac;
    if (!req) req = &zero_req;
    if (!ac) ac = &zero_ac;
    toulmin_context *ctx = toulmin_map_context_create();
    if (!ctx) return NULL;
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    bool ok = put(ctx, "amount", toulmin_value_float(req->amount)) &&
              put(ctx, "category", toulmin_value_string(req->category)) &&
              put(ctx, "requesterID", toulmin_value_string(req->requester_id)) &&
              put(ctx, "description", toulmin_value_string(req->description)) &&
              put(ctx, "requestMetadata", map_or_empty(req->metadata)) &&
              put(ctx, "approver", ac->approver ? toulmin_value_retain(ac->approver) : toulmin_value_nil()) &&
              put(ctx, "approverID", toulmin_value_string(ac->approver_id)) &&
              put(ctx, "approverRole", toulmin_value_string(ac->approver_role)) &&
              put(ctx, "approverLevel", toulmin_value_int(ac->approver_level)) &&
              put(ctx, "budget", toulmin_value_ptr(TANGOSTD_APPROVE_BUDGET_TYPE, ac->budget, NULL)) &&
              put(ctx, "orgTree", ac->org_tree ? toulmin_value_ptr(TANGOSTD_APPROVE_ORG_TREE_TYPE,
                                                                   (void *)ac->org_tree, NULL)
                                               : toulmin_value_nil()) &&
              put(ctx, "metadata", map_or_empty(ac->metadata));
    if (!ok) {
        toulmin_map_context_destroy(ctx);
        return NULL;
    }
    return ctx;
}
