#define _POSIX_C_SOURCE 200809L
#include "queue_internal.h"

#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"

/* Go publish.go / publish_tx.go / with_tx.go / apply_publish_opts.go */

tangstd_queue_publish_config tangstd__queue_apply_publish_config(const tangstd_queue_publish_config *cfg) {
    if (!cfg) return (tangstd_queue_publish_config){0, "normal"};
    return *cfg;
}

/* 초기화 여부를 보고 백엔드를 꺼낸다 */
static const tangstd_queue_backend *current_backend(tangine_error **err) {
    pthread_rwlock_rdlock(&tangstd__queue.mu);
    const tangstd_queue_backend *b = tangstd__queue.inited ? tangstd__queue.backend : NULL;
    bool inited = tangstd__queue.inited;
    pthread_rwlock_unlock(&tangstd__queue.mu);
    *err = inited ? NULL : tangstd__queue_err_not_initialized();
    return b;
}

static tangine_error *marshal(const tangine_value *payload, char **out, size_t *n) {
    tangstd__buf b = {0};
    tangine_error *err = tangstd__json_encode(&b, payload, NULL);
    if (err) {
        tangstd__buf_free(&b);
        return err;
    }
    *n = b.len;
    *out = tangstd__buf_take(&b);
    return *out ? NULL : tangine_errorf("out of memory");
}

/* WithTx 컨텍스트: 값 조회·저장은 base에 넘긴다 */
static void *tx_get(tangine_context *self, const char *key) {
    tangine_context *base = ((tangstd_queue_tx_context *)self)->base;
    return base ? base->get(base, key) : NULL;
}

static void tx_set(tangine_context *self, const char *key, void *value) {
    tangine_context *base = ((tangstd_queue_tx_context *)self)->base;
    if (base) base->set(base, key, value);
}

tangine_context *tangstd_queue_with_tx(tangstd_queue_tx_context *out, tangine_context *base, void *tx) {
    out->ctx.get = tx_get;
    out->ctx.set = tx_set;
    out->ctx.impl = out;
    out->base = base;
    out->tx = tx;
    return &out->ctx;
}

tangine_error *tangstd_queue_publish_tx(tangine_context *ctx, void *tx, const char *topic,
                                         const tangine_value *payload, const tangstd_queue_publish_config *cfg) {
    tangine_error *err;
    const tangstd_queue_backend *b = current_backend(&err);
    if (err) return err;
    tangstd_queue_publish_config c = tangstd__queue_apply_publish_config(cfg);
    char *data;
    size_t n;
    err = marshal(payload, &data, &n);
    if (err) return err;
    err = b->publish_tx(b->self, ctx, tx, topic, data, n, &c);
    free(data);
    return err;
}

tangine_error *tangstd_queue_publish(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                      void *user_data) {
    (void)user_data;
    tangine_error *err;
    const tangstd_queue_backend *b = current_backend(&err);
    if (err) return err;
    char *topic = NULL, *priority = NULL;
    tangine_value *payload = NULL;
    int64_t delay = 0;
    char *data = NULL;
    size_t n = 0;
    err = tangstd__arg_string(ctx, specs, n_specs, "topic", &topic);
    if (!err) err = tangine_arg(ctx, specs, n_specs, "payload", TANGINE_VALUE_ANY, &payload);
    if (!err) err = tangstd__opt_int(ctx, specs, n_specs, "delay", &delay);
    if (!err) err = tangstd__opt_string(ctx, specs, n_specs, "priority", &priority);
    if (!err) err = marshal(payload, &data, &n);
    if (!err) {
        tangstd_queue_publish_config cfg = {(int)delay, priority && priority[0] ? priority : "normal"};
        if (ctx && ctx->get == tx_get && ((tangstd_queue_tx_context *)ctx)->tx)
            err = b->publish_tx(b->self, ctx, ((tangstd_queue_tx_context *)ctx)->tx, topic, data, n, &cfg);
        else
            err = b->publish(b->self, ctx, topic, data, n, &cfg);
    }
    free(data);
    free(priority);
    tangine_value_release(payload);
    free(topic);
    return err;
}
