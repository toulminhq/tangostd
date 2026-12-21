#define _POSIX_C_SOURCE 200809L
#include "queue_internal.h"

#include <stdlib.h>
#include <string.h>

/* Go init.go / set_backend.go / subscribe.go / close.go */

tangstd__queue_state tangstd__queue = {.mu = PTHREAD_RWLOCK_INITIALIZER};

static tangine_error *typed(const char *type, const char *msg) {
    tangine_error *e = tangine_errorf("%s", msg);
    if (e) e->type = type;
    return e;
}

tangine_error *tangstd__queue_err_not_initialized(void) {
    return typed(TANGSTD_QUEUE_ERR_NOT_INITIALIZED, "queue: not initialized, call Init first");
}

tangine_error *tangstd__queue_err_tx_unsupported(void) {
    return typed(TANGSTD_QUEUE_ERR_TX_UNSUPPORTED, "queue: tx-bound publish not supported by current backend");
}

tangstd__queue_topic *tangstd__queue_find_topic(const char *topic) {
    for (size_t i = 0; i < tangstd__queue.n_topics; i++)
        if (strcmp(tangstd__queue.topics[i].name, topic) == 0) return &tangstd__queue.topics[i];
    return NULL;
}

tangine_error *tangstd__queue_copy_handlers(const char *topic, tangstd__queue_handler_entry **out, size_t *n) {
    *out = NULL;
    *n = 0;
    tangine_error *err = NULL;
    pthread_rwlock_rdlock(&tangstd__queue.mu);
    tangstd__queue_topic *t = tangstd__queue_find_topic(topic);
    if (t && t->n > 0) {
        *out = malloc(t->n * sizeof **out);
        if (!*out) err = tangine_errorf("out of memory");
        else {
            memcpy(*out, t->handlers, t->n * sizeof **out);
            *n = t->n;
        }
    }
    pthread_rwlock_unlock(&tangstd__queue.mu);
    return err;
}

/* 잠금을 잡은 채로 부른다 */
static void free_handlers(void) {
    for (size_t i = 0; i < tangstd__queue.n_topics; i++) {
        free(tangstd__queue.topics[i].name);
        free(tangstd__queue.topics[i].handlers);
    }
    free(tangstd__queue.topics);
    tangstd__queue.topics = NULL;
    tangstd__queue.n_topics = tangstd__queue.cap_topics = 0;
}

tangine_error *tangstd_queue_init(tangine_context *ctx, const char *backend_name) {
    (void)ctx;
    if (!backend_name || strcmp(backend_name, "memory") != 0)
        return tangine_errorf("queue: Init only accepts \"memory\"; use SetBackend for durable backends");
    pthread_rwlock_wrlock(&tangstd__queue.mu);
    tangstd__queue.backend = tangstd__queue_new_memory_backend();
    free_handlers(); /* Go: handlers = make(...) */
    tangstd__queue.has_handlers = true;
    tangstd__queue.inited = true;
    pthread_rwlock_unlock(&tangstd__queue.mu);
    return NULL;
}

void tangstd_queue_set_backend(const tangstd_queue_backend *backend) {
    pthread_rwlock_wrlock(&tangstd__queue.mu);
    tangstd__queue.backend = backend;
    tangstd__queue.has_handlers = true;
    tangstd__queue.inited = true;
    pthread_rwlock_unlock(&tangstd__queue.mu);
}

tangine_error *tangstd_queue_subscribe(const char *topic, tangstd_queue_handler handler, void *user_data) {
    tangine_error *err = NULL;
    pthread_rwlock_wrlock(&tangstd__queue.mu);
    tangstd__queue_topic *t = NULL;
    if (!tangstd__queue.has_handlers) err = tangstd__queue_err_not_initialized();
    else if (!(t = tangstd__queue_find_topic(topic))) {
        if (tangstd__queue.n_topics == tangstd__queue.cap_topics) {
            size_t cap = tangstd__queue.cap_topics ? tangstd__queue.cap_topics * 2 : 8;
            tangstd__queue_topic *nt = realloc(tangstd__queue.topics, cap * sizeof *nt);
            if (nt) {
                tangstd__queue.topics = nt;
                tangstd__queue.cap_topics = cap;
            }
        }
        char *name = tangstd__queue.n_topics < tangstd__queue.cap_topics ? strdup(topic) : NULL;
        if (!name) err = tangine_errorf("out of memory");
        else {
            t = &tangstd__queue.topics[tangstd__queue.n_topics++];
            *t = (tangstd__queue_topic){.name = name};
        }
    }
    if (t && t->n == t->cap) {
        size_t cap = t->cap ? t->cap * 2 : 4;
        tangstd__queue_handler_entry *nh = realloc(t->handlers, cap * sizeof *nh);
        if (!nh) err = tangine_errorf("out of memory");
        else {
            t->handlers = nh;
            t->cap = cap;
        }
    }
    if (t && !err) t->handlers[t->n++] = (tangstd__queue_handler_entry){handler, user_data};
    pthread_rwlock_unlock(&tangstd__queue.mu);
    return err;
}

tangine_error *tangstd_queue_close(void) {
    pthread_rwlock_wrlock(&tangstd__queue.mu);
    free_handlers();
    tangstd__queue.has_handlers = false;
    tangstd__queue.backend = NULL;
    tangstd__queue.inited = false;
    pthread_rwlock_unlock(&tangstd__queue.mu);
    return NULL;
}
