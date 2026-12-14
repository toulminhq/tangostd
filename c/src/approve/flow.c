#define _POSIX_C_SOURCE 200809L
#include "approve_internal.h"

#include <stdlib.h>
#include "../internal/internal.h"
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

tangostd_approve_flow *tangostd_approve_new_flow(const char *name) {
    tangostd_approve_flow *f = calloc(1, sizeof *f);
    if (!f) return NULL;
    f->name = strdup(name ? name : "");
    if (!f->name) {
        free(f);
        return NULL;
    }
    return f;
}

tangostd_approve_flow *tangostd_approve_flow_add_step(tangostd_approve_flow *f, const char *name, toulmin_graph *g) {
    if (!f) return NULL;
    char *n = strdup(name ? name : "");
    tangostd_approve_step *steps = n ? realloc(f->steps, (f->n_steps + 1) * sizeof *steps) : NULL;
    if (!steps) {
        free(n);
        return NULL;
    }
    f->steps = steps;
    f->steps[f->n_steps].name = n;
    f->steps[f->n_steps].graph = g;
    f->n_steps++;
    return f;
}

void tangostd_approve_flow_free(tangostd_approve_flow *f) {
    if (!f) return;
    for (size_t i = 0; i < f->n_steps; i++) free(f->steps[i].name);
    free(f->steps);
    free(f->name);
    free(f);
}

void tangostd_approve_flow_result_free(tangostd_approve_flow_result *r) {
    if (!r) return;
    for (size_t i = 0; i < r->n_steps; i++) {
        free((void *)r->steps[i].trace);
        free(r->steps[i].name);
        toulmin_results_destroy(r->steps[i].results);
        toulmin_map_context_destroy(r->steps[i].ctx);
    }
    free(r->steps);
    free(r);
}

/* Evaluate: 모든 단계를 차례로 평가한다(verdict > 0이어야 통과). 첫 거절에서 멈춘다. */
toulmin_error *tangostd_approve_flow_evaluate(const tangostd_approve_flow *f,
                                              const tangostd_approve_approval_request *req,
                                              tangostd_approve_step_context_func ctx_builder, void *user_data,
                                              tangostd_approve_flow_result **out) {
    *out = NULL;
    tangostd_approve_flow_result *result = calloc(1, sizeof *result);
    if (!result) return toulmin_errorf("out of memory");
    result->approved = true;
    const toulmin_eval_option opt = {TOULMIN_MATRIX, true, false};
    for (size_t i = 0; f && i < f->n_steps; i++) {
        const tangostd_approve_step *step = &f->steps[i];
        tangostd_approve_step_result *steps = realloc(result->steps, (result->n_steps + 1) * sizeof *steps);
        if (!steps) {
            tangostd_approve_flow_result_free(result);
            return toulmin_errorf("out of memory");
        }
        result->steps = steps;
        tangostd_approve_step_result *sr = &result->steps[result->n_steps];
        memset(sr, 0, sizeof *sr);
        sr->ctx = tangostd__approve_build_context(req, ctx_builder(step->name, user_data));
        sr->name = strdup(step->name);
        if (!sr->ctx || !sr->name) {
            free(sr->name);
            toulmin_map_context_destroy(sr->ctx);
            tangostd_approve_flow_result_free(result);
            return toulmin_errorf("out of memory");
        }
        result->n_steps++;
        toulmin_status st = toulmin_graph_evaluate(step->graph, sr->ctx, &opt, &sr->results);
        if (st != TOULMIN_OK) {
            toulmin_error *err = toulmin_errorf("%s", step->graph ? toulmin_graph_last_error(step->graph)
                                                                  : "graph is nil");
            tangostd_approve_flow_result_free(result);
            return err;
        }
        size_t n = 0;
        const toulmin_eval_result *items = toulmin_results_items(sr->results, &n);
        if (n > 0) {
            sr->verdict = tangostd__minimum(items, n);
            if (!tangostd__merge_trace(items, n, &sr->trace, &sr->n_trace)) {
                tangostd_approve_flow_result_free(result);
                return toulmin_errorf("out of memory");
            }
        } else {
            sr->verdict = -1;
        }
        if (sr->verdict <= 0) {
            result->approved = false;
            break;
        }
    }
    *out = result;
    return NULL;
}
