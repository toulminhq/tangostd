#ifndef TANGSTD_QUEUE_INTERNAL_H
#define TANGSTD_QUEUE_INTERNAL_H

#include <pthread.h>
#include <tangstd/queue.h>

/* 패키지 전역 상태 (Go mu / handlers / backend / inited) */
typedef struct tangstd__queue_handler_entry {
    tangstd_queue_handler fn;
    void *user_data;
} tangstd__queue_handler_entry;

typedef struct tangstd__queue_topic {
    char *name;
    tangstd__queue_handler_entry *handlers;
    size_t n, cap;
} tangstd__queue_topic;

typedef struct tangstd__queue_state {
    pthread_rwlock_t mu;
    bool has_handlers; /* Go handlers != nil */
    tangstd__queue_topic *topics;
    size_t n_topics, cap_topics;
    const tangstd_queue_backend *backend;
    bool inited;
} tangstd__queue_state;

extern tangstd__queue_state tangstd__queue;

/* 오류 */
tangine_error *tangstd__queue_err_not_initialized(void);
tangine_error *tangstd__queue_err_tx_unsupported(void);

/* 읽기 잠금을 잡은 채로 부른다. 없으면 NULL. */
tangstd__queue_topic *tangstd__queue_find_topic(const char *topic);

/* applyPublishOpts의 기본값: cfg == NULL이면 {0, "normal"} */
tangstd_queue_publish_config tangstd__queue_apply_publish_config(const tangstd_queue_publish_config *cfg);

/* newMemoryBackend — 정적 memory Backend */
const tangstd_queue_backend *tangstd__queue_new_memory_backend(void);

/* dispatchMessage — 토픽 핸들러를 차례로 부르고 "done" 또는 "failed"를 돌려준다(오류는 놓는다).
   Go는 핸들러 맵을 인자로 받지만 C는 전역 상태를 읽는다. */
const char *tangstd__queue_dispatch_message(tangine_context *ctx, const char *topic, const char *payload, size_t n);

/* 토픽 핸들러 목록을 읽기 잠금 아래 복사한다(*out은 호출자 free, 없으면 NULL·0). */
tangine_error *tangstd__queue_copy_handlers(const char *topic, tangstd__queue_handler_entry **out, size_t *n);

#endif
