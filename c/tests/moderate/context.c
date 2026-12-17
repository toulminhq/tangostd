#define _POSIX_C_SOURCE 200809L
#include "../../src/moderate/moderate_internal.h"

#include <stdlib.h>

#include "../../src/internal/internal.h"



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
