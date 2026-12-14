#define _POSIX_C_SOURCE 200809L
#include "moderate_internal.h"

#include <stdlib.h>

#include "../internal/internal.h"

struct tangostd_moderate_moderator {
    toulmin_graph *graph; /* 차용 */
};

static toulmin_value *str_or_empty(const char *s) { return toulmin_value_string(s ? s : ""); }

/* Go 구조체 포인터 대신 필드 이름을 키로 한 맵(nil 포인터는 nil). */
static toulmin_value *author_value(const tangostd_moderate_author *a) {
    if (!a) return toulmin_value_nil();
    toulmin_value *m = toulmin_value_map();
    if (!m) return NULL;
    if (toulmin_value_map_set(m, "ID", str_or_empty(a->id)) != TOULMIN_OK ||
        toulmin_value_map_set(m, "Verified", toulmin_value_bool(a->verified)) != TOULMIN_OK ||
        toulmin_value_map_set(m, "PostCount", toulmin_value_int(a->post_count)) != TOULMIN_OK ||
        toulmin_value_map_set(m, "TrustScore", toulmin_value_float(a->trust_score)) != TOULMIN_OK) {
        toulmin_value_release(m);
        return NULL;
    }
    return m;
}

static toulmin_value *channel_value(const tangostd_moderate_channel *c) {
    if (!c) return toulmin_value_nil();
    toulmin_value *m = toulmin_value_map();
    if (!m) return NULL;
    if (toulmin_value_map_set(m, "ID", str_or_empty(c->id)) != TOULMIN_OK ||
        toulmin_value_map_set(m, "Type", str_or_empty(c->type)) != TOULMIN_OK ||
        toulmin_value_map_set(m, "AgeGated", toulmin_value_bool(c->age_gated)) != TOULMIN_OK) {
        toulmin_value_release(m);
        return NULL;
    }
    return m;
}

static toulmin_value *media_value(const tangostd_moderate_content *c) {
    toulmin_value *l = toulmin_value_list();
    for (size_t i = 0; l && c && i < c->n_media_urls; i++) {
        if (toulmin_value_list_append(l, str_or_empty(c->media_urls[i])) != TOULMIN_OK) {
            toulmin_value_release(l);
            return NULL;
        }
    }
    return l;
}

static toulmin_value *map_or_nil(toulmin_value *m) { return m ? toulmin_value_retain(m) : toulmin_value_nil(); }

toulmin_context *tangostd__moderate_build_context(const tangostd_moderate_content *content,
                                                  const tangostd_moderate_content_context *cc) {
    toulmin_context *ctx = toulmin_map_context_create();
    if (!ctx) return NULL;
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    struct { const char *key; toulmin_value *v; } kv[] = {
        {"body", str_or_empty(content ? content->body : NULL)},
        {"mediaURLs", media_value(content)},
        {"contentType", str_or_empty(content ? content->content_type : NULL)},
        {"contentMetadata", map_or_nil(content ? content->metadata : NULL)},
        {"author", author_value(cc ? cc->author : NULL)},
        {"channel", channel_value(cc ? cc->channel : NULL)},
        {"metadata", map_or_nil(cc ? cc->metadata : NULL)},
    };
    bool ok = true;
    for (size_t i = 0; i < sizeof kv / sizeof kv[0]; i++) {
        if (!kv[i].v) { ok = false; continue; }
        if (ok) ctx->set(ctx, kv[i].key, kv[i].v);
        else toulmin_value_release(kv[i].v);
    }
    if (!ok) {
        toulmin_map_context_destroy(ctx);
        return NULL;
    }
    return ctx;
}

tangostd_moderate_moderator *tangostd_moderate_new_moderator(toulmin_graph *g) {
    tangostd_moderate_moderator *m = malloc(sizeof *m);
    if (m) m->graph = g;
    return m;
}

void tangostd_moderate_moderator_free(tangostd_moderate_moderator *m) { free(m); }

toulmin_error *tangostd_moderate_moderator_review(tangostd_moderate_moderator *m,
                                                  const tangostd_moderate_content *content,
                                                  const tangostd_moderate_content_context *cctx,
                                                  tangostd_moderate_review_result **out) {
    *out = NULL;
    tangostd_moderate_review_result *r = calloc(1, sizeof *r);
    toulmin_context *ctx = r ? tangostd__moderate_build_context(content, cctx) : NULL;
    if (!ctx) {
        free(r);
        return toulmin_errorf("out of memory");
    }
    toulmin_eval_option opt = {TOULMIN_MATRIX, true, false};
    toulmin_results *results = NULL;
    if (toulmin_graph_evaluate(m->graph, ctx, &opt, &results) != TOULMIN_OK) {
        const char *msg = toulmin_graph_last_error(m->graph);
        toulmin_error *err = toulmin_errorf("%s", msg ? msg : "toulmin: evaluate failed");
        toulmin_map_context_destroy(ctx);
        free(r);
        return err;
    }
    r->results_ = results;
    r->ctx_ = ctx;
    size_t n = 0;
    const toulmin_eval_result *items = toulmin_results_items(results, &n);
    if (n == 0) {
        r->allowed = false;
        r->verdict = -1;
        r->action = TANGOSTD_MODERATE_ACTION_BLOCK;
        *out = r;
        return NULL;
    }
    double v = tangostd__minimum(items, n);
    if (v > 0.3) r->action = TANGOSTD_MODERATE_ACTION_ALLOW;
    else if (v > 0) r->action = TANGOSTD_MODERATE_ACTION_FLAG;
    else r->action = TANGOSTD_MODERATE_ACTION_BLOCK;
    r->allowed = v > 0.3;
    r->verdict = v;
    if (!tangostd__merge_trace(items, n, &r->trace, &r->n_trace)) {
        tangostd_moderate_review_result_free(r);
        return toulmin_errorf("out of memory");
    }
    *out = r;
    return NULL;
}

void tangostd_moderate_review_result_free(tangostd_moderate_review_result *r) {
    if (!r) return;
    toulmin_results_destroy(r->results_);
    if (r->ctx_) toulmin_map_context_destroy(r->ctx_);
    free((void *)r->trace);
    free(r);
}
