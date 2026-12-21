#define _POSIX_C_SOURCE 200809L
#include <tangstd/cache.h>

#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"

/* Go memory_cache*.go / memory_entry.go / new_memory_cache.go — 인메모리 CacheModel.
   항목은 삽입 순서 배열(선형 탐색), RWMutex는 pthread_rwlock. */

typedef struct entry {
    char   *key;
    char   *value;      /* JSON */
    size_t  value_len;
    int64_t expires_at; /* 유닉스 나노초 */
} entry;

typedef struct memory_cache {
    tangstd_cache_model model;
    pthread_rwlock_t     mu;
    entry               *store;
    size_t               n, cap;
} memory_cache;

static entry *find(memory_cache *c, const char *key) {
    for (size_t i = 0; i < c->n; i++)
        if (strcmp(c->store[i].key, key) == 0) return &c->store[i];
    return NULL;
}

static tangine_error *mc_set(void *self, tangine_context *ctx, const char *key, const tangine_value *value, int64_t ttl_ns) {
    (void)ctx;
    memory_cache *c = self;
    tangstd__buf b = {0};
    tangine_error *err = tangstd__json_encode(&b, value, NULL);
    if (err) {
        tangstd__buf_free(&b);
        return err;
    }
    size_t len = b.len;
    char *data = tangstd__buf_take(&b);
    if (!data) return tangine_errorf("out of memory");
    /* Go time.Time은 2262년 너머도 나타내므로 유닉스 나노초 덧셈은 넘치면 끝값에 멈춘다 */
    int64_t now = tangstd__now(), expires;
    if (ttl_ns > 0 && now > INT64_MAX - ttl_ns) expires = INT64_MAX;
    else if (ttl_ns < 0 && now < INT64_MIN - ttl_ns) expires = INT64_MIN;
    else expires = now + ttl_ns;
    pthread_rwlock_wrlock(&c->mu);
    entry *e = find(c, key);
    if (e) {
        free(e->value);
    } else {
        if (c->n == c->cap) {
            size_t nc = c->cap ? c->cap * 2 : 8;
            entry *ns = realloc(c->store, nc * sizeof *ns);
            if (!ns) {
                pthread_rwlock_unlock(&c->mu);
                free(data);
                return tangine_errorf("out of memory");
            }
            c->store = ns;
            c->cap = nc;
        }
        char *k = strdup(key);
        if (!k) {
            pthread_rwlock_unlock(&c->mu);
            free(data);
            return tangine_errorf("out of memory");
        }
        e = &c->store[c->n++];
        e->key = k;
    }
    e->value = data;
    e->value_len = len;
    e->expires_at = expires;
    pthread_rwlock_unlock(&c->mu);
    return NULL;
}

/* 살아 있는 값을 dst(any)로 디코딩한다. 없거나 만료되면 found = false, 오류 없음. */
static tangine_error *mc_get(void *self, tangine_context *ctx, const char *key, bool *found, tangine_value **out) {
    (void)ctx;
    memory_cache *c = self;
    char *data = NULL;
    size_t len = 0;
    bool ok = false;
    int64_t expires = 0;
    pthread_rwlock_rdlock(&c->mu);
    entry *e = find(c, key);
    if (e) {
        ok = true;
        expires = e->expires_at;
        data = malloc(e->value_len + 1);
        if (data) memcpy(data, e->value, e->value_len + 1);
        len = e->value_len;
    }
    pthread_rwlock_unlock(&c->mu);
    if (!ok || tangstd__now() > expires) {
        free(data);
        *found = false;
        return NULL;
    }
    *found = true;
    if (!data) return tangine_errorf("out of memory");
    tangine_value *v = NULL;
    tangine_error *err = tangstd__json_decode(data, len, true, &v);
    free(data);
    if (err) return err;
    *out = v;
    return NULL;
}

static tangine_error *mc_del(void *self, tangine_context *ctx, const char *key) {
    (void)ctx;
    memory_cache *c = self;
    pthread_rwlock_wrlock(&c->mu);
    entry *e = find(c, key);
    if (e) {
        free(e->key);
        free(e->value);
        size_t i = (size_t)(e - c->store);
        memmove(&c->store[i], &c->store[i + 1], (c->n - i - 1) * sizeof *e);
        c->n--;
    }
    pthread_rwlock_unlock(&c->mu);
    return NULL;
}

static void mc_destroy(void *self) {
    memory_cache *c = self;
    if (!c) return;
    for (size_t i = 0; i < c->n; i++) {
        free(c->store[i].key);
        free(c->store[i].value);
    }
    free(c->store);
    pthread_rwlock_destroy(&c->mu);
    free(c);
}

tangstd_cache_model *tangstd_cache_new_memory_cache(void) {
    memory_cache *c = calloc(1, sizeof *c);
    if (!c) return NULL;
    if (pthread_rwlock_init(&c->mu, NULL) != 0) {
        free(c);
        return NULL;
    }
    c->model.set = mc_set;
    c->model.get = mc_get;
    c->model.del = mc_del;
    c->model.destroy = mc_destroy;
    c->model.self = c;
    return &c->model;
}
