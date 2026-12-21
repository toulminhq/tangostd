#define _POSIX_C_SOURCE 200809L
#include "../../src/moderate/moderate_internal.h"

#include <stdlib.h>

#include "../../src/internal/internal.h"



static tangine_value *str_or_empty(const char *s) { return tangine_value_string(s ? s : ""); }

/* Go 구조체 포인터 대신 필드 이름을 키로 한 맵(nil 포인터는 nil). */
static tangine_value *author_value(const tangstd_moderate_author *a) {
    if (!a) return tangine_value_nil();
    tangine_value *m = tangine_value_map();
    if (!m) return NULL;
    if (tangine_value_map_set(m, "ID", str_or_empty(a->id)) != TANGINE_OK ||
        tangine_value_map_set(m, "Verified", tangine_value_bool(a->verified)) != TANGINE_OK ||
        tangine_value_map_set(m, "PostCount", tangine_value_int(a->post_count)) != TANGINE_OK ||
        tangine_value_map_set(m, "TrustScore", tangine_value_float(a->trust_score)) != TANGINE_OK) {
        tangine_value_release(m);
        return NULL;
    }
    return m;
}

static tangine_value *channel_value(const tangstd_moderate_channel *c) {
    if (!c) return tangine_value_nil();
    tangine_value *m = tangine_value_map();
    if (!m) return NULL;
    if (tangine_value_map_set(m, "ID", str_or_empty(c->id)) != TANGINE_OK ||
        tangine_value_map_set(m, "Type", str_or_empty(c->type)) != TANGINE_OK ||
        tangine_value_map_set(m, "AgeGated", tangine_value_bool(c->age_gated)) != TANGINE_OK) {
        tangine_value_release(m);
        return NULL;
    }
    return m;
}

static tangine_value *media_value(const tangstd_moderate_content *c) {
    tangine_value *l = tangine_value_list();
    for (size_t i = 0; l && c && i < c->n_media_urls; i++) {
        if (tangine_value_list_append(l, str_or_empty(c->media_urls[i])) != TANGINE_OK) {
            tangine_value_release(l);
            return NULL;
        }
    }
    return l;
}

static tangine_value *map_or_nil(tangine_value *m) { return m ? tangine_value_retain(m) : tangine_value_nil(); }

tangine_context *tangstd__moderate_build_context(const tangstd_moderate_content *content,
                                                  const tangstd_moderate_content_context *cc) {
    tangine_context *ctx = tangine_map_context_create();
    if (!ctx) return NULL;
    tangine_map_context_set_value_destructor(ctx, tangine_value_release);
    struct { const char *key; tangine_value *v; } kv[] = {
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
        else tangine_value_release(kv[i].v);
    }
    if (!ok) {
        tangine_map_context_destroy(ctx);
        return NULL;
    }
    return ctx;
}
