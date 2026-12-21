#define _POSIX_C_SOURCE 200809L
#include "../../src/approve/approve_internal.h"

#include <stdlib.h>
#include "../../src/internal/internal.h"
#include <string.h>

/* ctx에 값을 넣는다(v를 가져간다). v가 NULL(할당 실패)이면 false. */
static bool put(tangine_context *ctx, const char *key, tangine_value *v) {
    if (!v) return false;
    ctx->set(ctx, key, v);
    return true;
}

/* nil 맵(Go의 typed nil map)은 빈 맵으로 담는다: Arg[map[string]any]가 오류 없이 받고 키가 없다. */
static tangine_value *map_or_empty(tangine_value *m) {
    return m ? tangine_value_retain(m) : tangine_value_map();
}

tangine_context *tangstd__approve_build_context(const tangstd_approve_approval_request *req,
                                                 const tangstd_approve_approval_context *ac) {
    static const tangstd_approve_approval_request zero_req;
    static const tangstd_approve_approval_context zero_ac;
    if (!req) req = &zero_req;
    if (!ac) ac = &zero_ac;
    tangine_context *ctx = tangine_map_context_create();
    if (!ctx) return NULL;
    tangine_map_context_set_value_destructor(ctx, tangine_value_release);
    bool ok = put(ctx, "amount", tangine_value_float(req->amount)) &&
              put(ctx, "category", tangine_value_string(req->category)) &&
              put(ctx, "requesterID", tangine_value_string(req->requester_id)) &&
              put(ctx, "description", tangine_value_string(req->description)) &&
              put(ctx, "requestMetadata", map_or_empty(req->metadata)) &&
              put(ctx, "approver", ac->approver ? tangine_value_retain(ac->approver) : tangine_value_nil()) &&
              put(ctx, "approverID", tangine_value_string(ac->approver_id)) &&
              put(ctx, "approverRole", tangine_value_string(ac->approver_role)) &&
              put(ctx, "approverLevel", tangine_value_int(ac->approver_level)) &&
              put(ctx, "budget", tangine_value_ptr(TANGSTD_APPROVE_BUDGET_TYPE, ac->budget, NULL)) &&
              put(ctx, "orgTree", ac->org_tree ? tangine_value_ptr(TANGSTD_APPROVE_ORG_TREE_TYPE,
                                                                   (void *)ac->org_tree, NULL)
                                               : tangine_value_nil()) &&
              put(ctx, "metadata", map_or_empty(ac->metadata));
    if (!ok) {
        tangine_map_context_destroy(ctx);
        return NULL;
    }
    return ctx;
}
