#include <tangostd/session.h>
#include <tangostd/cache.h>
#include <stdlib.h>

/* One independent cache per session store. The public C vtables have distinct types. */
typedef struct {
    tangostd_session_model model;
    tangostd_cache_model *cache;
} memory_session;

static toulmin_error *ms_set(void *self, toulmin_context *ctx, const char *key, const toulmin_value *value, int64_t ttl_ns) {
    tangostd_cache_model *c = ((memory_session *)self)->cache;
    return c->set(c->self, ctx, key, value, ttl_ns);
}

static toulmin_error *ms_get(void *self, toulmin_context *ctx, const char *key, bool *found, toulmin_value **out) {
    tangostd_cache_model *c = ((memory_session *)self)->cache;
    return c->get(c->self, ctx, key, found, out);
}

static toulmin_error *ms_del(void *self, toulmin_context *ctx, const char *key) {
    tangostd_cache_model *c = ((memory_session *)self)->cache;
    return c->del(c->self, ctx, key);
}

static void ms_destroy(void *self) {
    memory_session *s = self;
    if (!s) return;
    s->cache->destroy(s->cache->self);
    free(s);
}

tangostd_session_model *tangostd_session_new_memory_session(void) {
    memory_session *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->cache = tangostd_cache_new_memory_cache();
    if (!s->cache) {
        free(s);
        return NULL;
    }
    s->model = (tangostd_session_model){.set=ms_set, .get=ms_get, .del=ms_del, .destroy=ms_destroy, .self=s};
    return &s->model;
}
