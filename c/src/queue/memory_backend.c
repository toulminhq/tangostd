#define _POSIX_C_SOURCE 200809L
#include "queue_internal.h"

#include <stdlib.h>

/* Go memory_backend*.go / new_memory_backend.go / dispatch_message.go
   memory 백엔드는 핸들러를 동기 호출한다 — 내구성·지연·우선순위가 없다. */

/* 토픽 핸들러를 순서대로 부르고 첫 오류에서 멈춘다. delay·priority는 무시한다. */
static toulmin_error *mb_publish(void *self, toulmin_context *ctx, const char *topic, const char *data, size_t n,
                                 const tangostd_queue_publish_config *cfg) {
    (void)self;
    (void)cfg;
    tangostd__queue_handler_entry *hs;
    size_t nh;
    toulmin_error *err = tangostd__queue_copy_handlers(topic, &hs, &nh);
    for (size_t i = 0; !err && i < nh; i++) err = hs[i].fn(ctx, data, n, hs[i].user_data);
    free(hs);
    return err;
}

/* 동기 호출은 트랜잭션을 지킬 수 없어 항상 ErrTxUnsupported */
static toulmin_error *mb_publish_tx(void *self, toulmin_context *ctx, void *tx, const char *topic, const char *data,
                                    size_t n, const tangostd_queue_publish_config *cfg) {
    (void)self, (void)ctx, (void)tx, (void)topic, (void)data, (void)n, (void)cfg;
    return tangostd__queue_err_tx_unsupported();
}

static const tangostd_queue_backend memory_backend = {mb_publish, mb_publish_tx, NULL};

const tangostd_queue_backend *tangostd__queue_new_memory_backend(void) { return &memory_backend; }

const char *tangostd__queue_dispatch_message(toulmin_context *ctx, const char *topic, const char *payload, size_t n) {
    tangostd__queue_handler_entry *hs;
    size_t nh;
    toulmin_error *err = tangostd__queue_copy_handlers(topic, &hs, &nh);
    for (size_t i = 0; !err && i < nh; i++) err = hs[i].fn(ctx, payload, n, hs[i].user_data);
    free(hs);
    if (err) {
        toulmin_error_free(err);
        return "failed";
    }
    return "done";
}
