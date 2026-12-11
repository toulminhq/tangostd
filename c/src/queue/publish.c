#define _POSIX_C_SOURCE 200809L
#include "queue_internal.h"

#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"

/* Go publish.go / publish_tx.go / with_tx.go / apply_publish_opts.go */

tangostd_queue_publish_config tangostd__queue_apply_publish_config(const tangostd_queue_publish_config *cfg) {
    if (!cfg) return (tangostd_queue_publish_config){0, "normal"};
    return *cfg;
}

/* 초기화 여부를 보고 백엔드를 꺼낸다 */
static const tangostd_queue_backend *current_backend(toulmin_error **err) {
    pthread_rwlock_rdlock(&tangostd__queue.mu);
    const tangostd_queue_backend *b = tangostd__queue.inited ? tangostd__queue.backend : NULL;
    bool inited = tangostd__queue.inited;
    pthread_rwlock_unlock(&tangostd__queue.mu);
    *err = inited ? NULL : tangostd__queue_err_not_initialized();
    return b;
}

static toulmin_error *marshal(const toulmin_value *payload, char **out, size_t *n) {
    tangostd__buf b = {0};
    toulmin_error *err = tangostd__json_encode(&b, payload, NULL);
    if (err) {
        tangostd__buf_free(&b);
        return err;
    }
    *n = b.len;
    *out = tangostd__buf_take(&b);
    return *out ? NULL : toulmin_errorf("out of memory");
}

/* WithTx 컨텍스트: 값 조회·저장은 base에 넘긴다 */
static void *tx_get(toulmin_context *self, const char *key) {
    toulmin_context *base = ((tangostd_queue_tx_context *)self)->base;
    return base ? base->get(base, key) : NULL;
}

static void tx_set(toulmin_context *self, const char *key, void *value) {
    toulmin_context *base = ((tangostd_queue_tx_context *)self)->base;
    if (base) base->set(base, key, value);
}

toulmin_context *tangostd_queue_with_tx(tangostd_queue_tx_context *out, toulmin_context *base, void *tx) {
    out->ctx.get = tx_get;
    out->ctx.set = tx_set;
    out->ctx.impl = out;
    out->base = base;
    out->tx = tx;
    return &out->ctx;
}

toulmin_error *tangostd_queue_publish_tx(toulmin_context *ctx, void *tx, const char *topic,
                                         const toulmin_value *payload, const tangostd_queue_publish_config *cfg) {
    toulmin_error *err;
    const tangostd_queue_backend *b = current_backend(&err);
    if (err) return err;
    tangostd_queue_publish_config c = tangostd__queue_apply_publish_config(cfg);
    char *data;
    size_t n;
    err = marshal(payload, &data, &n);
    if (err) return err;
    err = b->publish_tx(b->self, ctx, tx, topic, data, n, &c);
    free(data);
    return err;
}

toulmin_error *tangostd_queue_publish(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                      void *user_data) {
    (void)user_data;
    toulmin_error *err;
    const tangostd_queue_backend *b = current_backend(&err);
    if (err) return err;
    char *topic = NULL, *priority = NULL;
    toulmin_value *payload = NULL;
    int64_t delay = 0;
    char *data = NULL;
    size_t n = 0;
    err = tangostd__arg_string(ctx, specs, n_specs, "topic", &topic);
    if (!err) err = toulmin_arg(ctx, specs, n_specs, "payload", TOULMIN_VALUE_ANY, &payload);
    if (!err) err = tangostd__opt_int(ctx, specs, n_specs, "delay", &delay);
    if (!err) err = tangostd__opt_string(ctx, specs, n_specs, "priority", &priority);
    if (!err) err = marshal(payload, &data, &n);
    if (!err) {
        tangostd_queue_publish_config cfg = {(int)delay, priority && priority[0] ? priority : "normal"};
        if (ctx && ctx->get == tx_get && ((tangostd_queue_tx_context *)ctx)->tx)
            err = b->publish_tx(b->self, ctx, ((tangostd_queue_tx_context *)ctx)->tx, topic, data, n, &cfg);
        else
            err = b->publish(b->self, ctx, topic, data, n, &cfg);
    }
    free(data);
    free(priority);
    toulmin_value_release(payload);
    free(topic);
    return err;
}
