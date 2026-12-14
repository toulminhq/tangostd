#define _POSIX_C_SOURCE 200809L
#include "feature_internal.h"

#include <stdlib.h>
#include "../internal/internal.h"
#include <string.h>

/* Flags: NewFlags, Register, IsEnabled, EvaluateTrace, List, buildFeatureContext, FeatureResult 해제 */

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

tangostd_feature_flags *tangostd_feature_new_flags(void) { return calloc(1, sizeof(tangostd_feature_flags)); }

void tangostd_feature_flags_free(tangostd_feature_flags *f) {
    if (!f) return;
    for (size_t i = 0; i < f->n; i++) free(f->names[i]);
    free(f->names);
    free(f->graphs);
    free(f);
}

static toulmin_graph *find(const tangostd_feature_flags *f, const char *name) {
    for (size_t i = 0; i < f->n; i++)
        if (strcmp(f->names[i], name) == 0) return f->graphs[i];
    return NULL;
}

toulmin_status tangostd_feature_flags_register(tangostd_feature_flags *f, const char *name, toulmin_graph *g) {
    if (!f || !name || !g) return TOULMIN_ERR_INVALID_ARG;
    for (size_t i = 0; i < f->n; i++) {
        if (strcmp(f->names[i], name) == 0) {
            f->graphs[i] = g;
            return TOULMIN_OK;
        }
    }
    if (f->n == f->cap) {
        size_t nc = f->cap ? f->cap * 2 : 4;
        char **nn = realloc(f->names, nc * sizeof *nn);
        if (!nn) return TOULMIN_ERR_NOMEM;
        f->names = nn;
        toulmin_graph **ng = realloc(f->graphs, nc * sizeof *ng);
        if (!ng) return TOULMIN_ERR_NOMEM;
        f->graphs = ng;
        f->cap = nc;
    }
    char *copy = strdup(name);
    if (!copy) return TOULMIN_ERR_NOMEM;
    f->names[f->n] = copy;
    f->graphs[f->n] = g;
    f->n++;
    return TOULMIN_OK;
}

/* 그래프를 평가한다. 성공 시 *out_ctx·*out_results(호출자 해제). */
static toulmin_error *evaluate(tangostd_feature_flags *f, const char *name, const tangostd_feature_user_context *uctx,
                               bool trace, toulmin_context **out_ctx, toulmin_results **out_results) {
    *out_ctx = NULL;
    *out_results = NULL;
    toulmin_graph *g = (f && name) ? find(f, name) : NULL;
    if (!g) return toulmin_errorf("feature not registered: %s", name ? name : "");
    toulmin_context *ctx = tangostd__feature_build_feature_context(name, uctx);
    if (!ctx) return toulmin_errorf("out of memory");
    toulmin_eval_option opt = {TOULMIN_MATRIX, trace, false};
    toulmin_results *res = NULL;
    if (toulmin_graph_evaluate(g, ctx, &opt, &res) != TOULMIN_OK) {
        toulmin_error *err = toulmin_errorf("%s", toulmin_graph_last_error(g));
        toulmin_map_context_destroy(ctx);
        return err;
    }
    *out_ctx = ctx;
    *out_results = res;
    return NULL;
}

toulmin_error *tangostd_feature_flags_is_enabled(tangostd_feature_flags *f, const char *name,
                                                 const tangostd_feature_user_context *uctx, bool *out) {
    *out = false;
    toulmin_context *ctx;
    toulmin_results *res;
    toulmin_error *err = evaluate(f, name, uctx, false, &ctx, &res);
    if (err) return err;
    size_t n;
    const toulmin_eval_result *items = toulmin_results_items(res, &n);
    *out = n > 0 && tangostd__minimum(items, n) > 0;
    toulmin_results_destroy(res);
    toulmin_map_context_destroy(ctx);
    return NULL;
}

toulmin_error *tangostd_feature_flags_evaluate_trace(tangostd_feature_flags *f, const char *name,
                                                     const tangostd_feature_user_context *uctx,
                                                     tangostd_feature_feature_result **out) {
    *out = NULL;
    toulmin_context *ctx;
    toulmin_results *res;
    toulmin_error *err = evaluate(f, name, uctx, true, &ctx, &res);
    if (err) return err;
    tangostd_feature_feature_result *r = calloc(1, sizeof *r);
    if (r) r->name = strdup(name);
    if (!r || !r->name) {
        free(r);
        toulmin_results_destroy(res);
        toulmin_map_context_destroy(ctx);
        return toulmin_errorf("out of memory");
    }
    r->results_ = res;
    r->ctx_ = ctx;
    size_t n;
    const toulmin_eval_result *items = toulmin_results_items(res, &n);
    if (n == 0) {
        r->enabled = false;
        r->verdict = -1;
    } else {
        r->verdict = tangostd__minimum(items, n);
        r->enabled = r->verdict > 0;
        if (!tangostd__merge_trace(items, n, &r->trace, &r->n_trace)) {
            tangostd_feature_feature_result_free(r);
            return toulmin_errorf("out of memory");
        }
    }
    *out = r;
    return NULL;
}

void tangostd_feature_feature_result_free(tangostd_feature_feature_result *r) {
    if (!r) return;
    toulmin_results_destroy(r->results_);
    toulmin_map_context_destroy(r->ctx_);
    free(r->name);
    free((void *)r->trace);
    free(r);
}

toulmin_error *tangostd_feature_flags_list(tangostd_feature_flags *f, const tangostd_feature_user_context *uctx,
                                           toulmin_value **out) {
    *out = NULL;
    if (!f) return NULL;
    toulmin_value *enabled = NULL;
    for (size_t i = 0; i < f->n; i++) {
        bool ok;
        toulmin_error *err = tangostd_feature_flags_is_enabled(f, f->names[i], uctx, &ok);
        if (err) {
            toulmin_value_release(enabled);
            return err;
        }
        if (!ok) continue;
        if (!enabled && !(enabled = toulmin_value_list())) return toulmin_errorf("out of memory");
        if (toulmin_value_list_append(enabled, toulmin_value_string(f->names[i])) != TOULMIN_OK) {
            toulmin_value_release(enabled);
            return toulmin_errorf("out of memory");
        }
    }
    *out = enabled;
    return NULL;
}
