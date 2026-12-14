#define _POSIX_C_SOURCE 200809L
#include "state_internal.h"
#include "../internal/internal.h"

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

/* NewMachine: 빈 Machine */
tangostd_state_machine *tangostd_state_new_machine(void) {
    return calloc(1, sizeof(tangostd_state_machine));
}

void tangostd_state_machine_free(tangostd_state_machine *m) {
    if (!m) return;
    for (size_t i = 0; i < m->n_transitions; i++) {
        tangostd__state_transition *t = &m->transitions[i];
        free(t->key);
        free(t->from);
        free(t->event);
        free(t->to);
    }
    free(m->transitions);
    free(m->order);
    free(m);
}

static tangostd__state_transition *tangostd__state_lookup(const tangostd_state_machine *m, const char *from,
                                                          const char *event) {
    char *key = tangostd__sprintf("%s:%s", from ? from : "", event ? event : "");
    if (!key) return NULL;
    tangostd__state_transition *found = NULL;
    for (size_t i = 0; i < m->n_transitions && !found; i++)
        if (strcmp(m->transitions[i].key, key) == 0) found = &m->transitions[i];
    free(key);
    return found;
}

static char *tangostd__state_dup(const char *s) { return strdup(s ? s : ""); }

/* Add: 전이 graph 등록 */
toulmin_status tangostd_state_machine_add(tangostd_state_machine *m, const char *from, const char *event,
                                          const char *to, toulmin_graph *g) {
    if (!m) return TOULMIN_ERR_INVALID_ARG;
    char *key = tangostd__sprintf("%s:%s", from ? from : "", event ? event : "");
    char *f = tangostd__state_dup(from), *e = tangostd__state_dup(event), *t = tangostd__state_dup(to);
    if (!key || !f || !e || !t) goto nomem;
    if (m->n_order == m->cap_order) {
        size_t nc = m->cap_order ? m->cap_order * 2 : 4;
        size_t *o = realloc(m->order, nc * sizeof *o);
        if (!o) goto nomem;
        m->order = o;
        m->cap_order = nc;
    }
    size_t idx = m->n_transitions;
    for (size_t i = 0; i < m->n_transitions; i++)
        if (strcmp(m->transitions[i].key, key) == 0) idx = i;
    if (idx == m->n_transitions) {
        if (m->n_transitions == m->cap_transitions) {
            size_t nc = m->cap_transitions ? m->cap_transitions * 2 : 4;
            tangostd__state_transition *tr = realloc(m->transitions, nc * sizeof *tr);
            if (!tr) goto nomem;
            m->transitions = tr;
            m->cap_transitions = nc;
        }
        m->n_transitions++;
    } else {
        tangostd__state_transition *old = &m->transitions[idx];
        free(old->key);
        free(old->from);
        free(old->event);
        free(old->to);
    }
    m->transitions[idx] = (tangostd__state_transition){key, f, e, t, g};
    m->order[m->n_order++] = idx;
    return TOULMIN_OK;
nomem:
    free(key);
    free(f);
    free(e);
    free(t);
    return TOULMIN_ERR_NOMEM;
}

static toulmin_error *tangostd__state_not_registered(const tangostd_state_transition_request *req) {
    return toulmin_errorf("no transition registered for %s:%s", req->from ? req->from : "",
                          req->event ? req->event : "");
}

/* evaluate 공통: 성공 시 *out_results·*out_ctx(호출자가 놓는다). */
static toulmin_error *tangostd__state_evaluate(tangostd__state_transition *t,
                                               const tangostd_state_transition_request *req,
                                               const tangostd_state_transition_context *tctx, bool trace,
                                               toulmin_results **out_results, toulmin_context **out_ctx) {
    *out_results = NULL;
    *out_ctx = NULL;
    static const tangostd_state_transition_context empty = {0};
    toulmin_context *ctx = tangostd__state_build_state_context(req, tctx ? tctx : &empty);
    if (!ctx) return toulmin_errorf("state: out of memory");
    toulmin_eval_option opt = {TOULMIN_MATRIX, trace, false};
    toulmin_results *results = NULL;
    if (toulmin_graph_evaluate(t->graph, ctx, &opt, &results) != TOULMIN_OK) {
        toulmin_error *e = toulmin_errorf("%s", toulmin_graph_last_error(t->graph));
        toulmin_map_context_destroy(ctx);
        return e;
    }
    *out_results = results;
    *out_ctx = ctx;
    return NULL;
}

/* Can: 전이 가능 여부 판정 */
toulmin_error *tangostd_state_machine_can(tangostd_state_machine *m, const tangostd_state_transition_request *req,
                                          const tangostd_state_transition_context *tctx, double *out_verdict) {
    *out_verdict = -1;
    tangostd__state_transition *t = tangostd__state_lookup(m, req->from, req->event);
    if (!t) return tangostd__state_not_registered(req);
    toulmin_results *results;
    toulmin_context *ctx;
    toulmin_error *err = tangostd__state_evaluate(t, req, tctx, false, &results, &ctx);
    if (err) return err;
    size_t n = 0;
    const toulmin_eval_result *items = toulmin_results_items(results, &n);
    if (n > 0) *out_verdict = tangostd__minimum(items, n);
    toulmin_results_destroy(results);
    toulmin_map_context_destroy(ctx);
    return NULL;
}

typedef struct tangostd__state_trace_priv {
    toulmin_results *results;
    toulmin_context *ctx;
} tangostd__state_trace_priv;

void tangostd_state_trace_result_free(tangostd_state_trace_result *r) {
    if (!r) return;
    tangostd__state_trace_priv *p = r->priv_;
    if (p) {
        toulmin_results_destroy(p->results);
        toulmin_map_context_destroy(p->ctx);
        free(p);
    }
    free(r->from);
    free(r->to);
    free(r->event);
    free((void *)r->trace);
    free(r);
}

/* CanTrace: 전이 가능 여부 + 판정 근거 */
toulmin_error *tangostd_state_machine_can_trace(tangostd_state_machine *m, const tangostd_state_transition_request *req,
                                                const tangostd_state_transition_context *tctx,
                                                tangostd_state_trace_result **out) {
    *out = NULL;
    tangostd__state_transition *t = tangostd__state_lookup(m, req->from, req->event);
    if (!t) return tangostd__state_not_registered(req);
    toulmin_results *results;
    toulmin_context *ctx;
    toulmin_error *err = tangostd__state_evaluate(t, req, tctx, true, &results, &ctx);
    if (err) return err;
    tangostd_state_trace_result *r = calloc(1, sizeof *r);
    tangostd__state_trace_priv *p = calloc(1, sizeof *p);
    if (r) {
        r->from = strdup(t->from);
        r->to = strdup(t->to);
        r->event = strdup(t->event);
    }
    if (!r || !p || !r->from || !r->to || !r->event) {
        free(p);
        tangostd_state_trace_result_free(r);
        toulmin_results_destroy(results);
        toulmin_map_context_destroy(ctx);
        return toulmin_errorf("state: out of memory");
    }
    p->results = results;
    p->ctx = ctx;
    r->priv_ = p;
    r->verdict = -1;
    size_t n = 0;
    const toulmin_eval_result *items = toulmin_results_items(results, &n);
    if (n > 0) {
        r->verdict = tangostd__minimum(items, n);
        if (!tangostd__merge_trace(items, n, &r->trace, &r->n_trace)) {
            tangostd_state_trace_result_free(r);
            return toulmin_errorf("out of memory");
        }
    }
    *out = r;
    return NULL;
}

/* Mermaid: 등록된 전이 목록에서 Mermaid stateDiagram-v2 */
char *tangostd_state_machine_mermaid(const tangostd_state_machine *m) {
    tangostd__buf b = {0};
    tangostd__buf_puts(&b, "stateDiagram-v2\n");
    for (size_t i = 0; m && i < m->n_order; i++) {
        const tangostd__state_transition *t = &m->transitions[m->order[i]];
        tangostd__buf_printf(&b, "    %s --> %s : %s\n", t->from, t->to, t->event);
    }
    return tangostd__buf_take(&b);
}
