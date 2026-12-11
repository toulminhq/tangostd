#define _POSIX_C_SOURCE 200809L
#include "queue_internal.h"

#include <stdlib.h>
#include <string.h>

/* Go init.go / set_backend.go / subscribe.go / close.go */

tangostd__queue_state tangostd__queue = {.mu = PTHREAD_RWLOCK_INITIALIZER};

static toulmin_error *typed(const char *type, const char *msg) {
    toulmin_error *e = toulmin_errorf("%s", msg);
    if (e) e->type = type;
    return e;
}

toulmin_error *tangostd__queue_err_not_initialized(void) {
    return typed(TANGOSTD_QUEUE_ERR_NOT_INITIALIZED, "queue: not initialized, call Init first");
}

toulmin_error *tangostd__queue_err_tx_unsupported(void) {
    return typed(TANGOSTD_QUEUE_ERR_TX_UNSUPPORTED, "queue: tx-bound publish not supported by current backend");
}

tangostd__queue_topic *tangostd__queue_find_topic(const char *topic) {
    for (size_t i = 0; i < tangostd__queue.n_topics; i++)
        if (strcmp(tangostd__queue.topics[i].name, topic) == 0) return &tangostd__queue.topics[i];
    return NULL;
}

toulmin_error *tangostd__queue_copy_handlers(const char *topic, tangostd__queue_handler_entry **out, size_t *n) {
    *out = NULL;
    *n = 0;
    toulmin_error *err = NULL;
    pthread_rwlock_rdlock(&tangostd__queue.mu);
    tangostd__queue_topic *t = tangostd__queue_find_topic(topic);
    if (t && t->n > 0) {
        *out = malloc(t->n * sizeof **out);
        if (!*out) err = toulmin_errorf("out of memory");
        else {
            memcpy(*out, t->handlers, t->n * sizeof **out);
            *n = t->n;
        }
    }
    pthread_rwlock_unlock(&tangostd__queue.mu);
    return err;
}

/* 잠금을 잡은 채로 부른다 */
static void free_handlers(void) {
    for (size_t i = 0; i < tangostd__queue.n_topics; i++) {
        free(tangostd__queue.topics[i].name);
        free(tangostd__queue.topics[i].handlers);
    }
    free(tangostd__queue.topics);
    tangostd__queue.topics = NULL;
    tangostd__queue.n_topics = tangostd__queue.cap_topics = 0;
}

toulmin_error *tangostd_queue_init(toulmin_context *ctx, const char *backend_name) {
    (void)ctx;
    if (!backend_name || strcmp(backend_name, "memory") != 0)
        return toulmin_errorf("queue: Init only accepts \"memory\"; use SetBackend for durable backends");
    pthread_rwlock_wrlock(&tangostd__queue.mu);
    tangostd__queue.backend = tangostd__queue_new_memory_backend();
    free_handlers(); /* Go: handlers = make(...) */
    tangostd__queue.has_handlers = true;
    tangostd__queue.inited = true;
    pthread_rwlock_unlock(&tangostd__queue.mu);
    return NULL;
}

void tangostd_queue_set_backend(const tangostd_queue_backend *backend) {
    pthread_rwlock_wrlock(&tangostd__queue.mu);
    tangostd__queue.backend = backend;
    tangostd__queue.has_handlers = true;
    tangostd__queue.inited = true;
    pthread_rwlock_unlock(&tangostd__queue.mu);
}

toulmin_error *tangostd_queue_subscribe(const char *topic, tangostd_queue_handler handler, void *user_data) {
    toulmin_error *err = NULL;
    pthread_rwlock_wrlock(&tangostd__queue.mu);
    tangostd__queue_topic *t = NULL;
    if (!tangostd__queue.has_handlers) err = tangostd__queue_err_not_initialized();
    else if (!(t = tangostd__queue_find_topic(topic))) {
        if (tangostd__queue.n_topics == tangostd__queue.cap_topics) {
            size_t cap = tangostd__queue.cap_topics ? tangostd__queue.cap_topics * 2 : 8;
            tangostd__queue_topic *nt = realloc(tangostd__queue.topics, cap * sizeof *nt);
            if (nt) {
                tangostd__queue.topics = nt;
                tangostd__queue.cap_topics = cap;
            }
        }
        char *name = tangostd__queue.n_topics < tangostd__queue.cap_topics ? strdup(topic) : NULL;
        if (!name) err = toulmin_errorf("out of memory");
        else {
            t = &tangostd__queue.topics[tangostd__queue.n_topics++];
            *t = (tangostd__queue_topic){.name = name};
        }
    }
    if (t && t->n == t->cap) {
        size_t cap = t->cap ? t->cap * 2 : 4;
        tangostd__queue_handler_entry *nh = realloc(t->handlers, cap * sizeof *nh);
        if (!nh) err = toulmin_errorf("out of memory");
        else {
            t->handlers = nh;
            t->cap = cap;
        }
    }
    if (t && !err) t->handlers[t->n++] = (tangostd__queue_handler_entry){handler, user_data};
    pthread_rwlock_unlock(&tangostd__queue.mu);
    return err;
}

toulmin_error *tangostd_queue_close(void) {
    pthread_rwlock_wrlock(&tangostd__queue.mu);
    free_handlers();
    tangostd__queue.has_handlers = false;
    tangostd__queue.backend = NULL;
    tangostd__queue.inited = false;
    pthread_rwlock_unlock(&tangostd__queue.mu);
    return NULL;
}
