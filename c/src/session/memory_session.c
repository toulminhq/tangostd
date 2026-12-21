#include <tangstd/session.h>
#include <tangstd/cache.h>
#include <stdlib.h>

/* One independent cache per session store. The public C vtables have distinct types. */
typedef struct {
    tangstd_session_model model;
    tangstd_cache_model *cache;
} memory_session;

static tangine_error *ms_set(void *self, tangine_context *ctx, const char *key, const tangine_value *value, int64_t ttl_ns) {
    tangstd_cache_model *c = ((memory_session *)self)->cache;
    return c->set(c->self, ctx, key, value, ttl_ns);
}

static tangine_error *ms_get(void *self, tangine_context *ctx, const char *key, bool *found, tangine_value **out) {
    tangstd_cache_model *c = ((memory_session *)self)->cache;
    return c->get(c->self, ctx, key, found, out);
}

static tangine_error *ms_del(void *self, tangine_context *ctx, const char *key) {
    tangstd_cache_model *c = ((memory_session *)self)->cache;
    return c->del(c->self, ctx, key);
}

static void ms_destroy(void *self) {
    memory_session *s = self;
    if (!s) return;
    s->cache->destroy(s->cache->self);
    free(s);
}

tangstd_session_model *tangstd_session_new_memory_session(void) {
    memory_session *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->cache = tangstd_cache_new_memory_cache();
    if (!s->cache) {
        free(s);
        return NULL;
    }
    s->model = (tangstd_session_model){.set=ms_set, .get=ms_get, .del=ms_del, .destroy=ms_destroy, .self=s};
    return &s->model;
}
