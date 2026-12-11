#define _POSIX_C_SOURCE 200809L
#include <tangostd/queue.h>

#include <stdlib.h>

#include "../../src/queue/queue_internal.h"
#include "test.h"

/* fakeBackend — 마지막 발행을 기록하고 정해 둔 오류를 돌려준다(err는 매번 새로 만든다) */
typedef struct fake_backend {
    tangostd_queue_backend b;
    char topic[64];
    char data[256];
    void *tx;
    int delay;
    char priority[16];
    const char *err_msg;
} fake_backend;

static void record(fake_backend *f, void *tx, const char *topic, const char *data, size_t n,
                   const tangostd_queue_publish_config *cfg) {
    f->tx = tx;
    snprintf(f->topic, sizeof f->topic, "%s", topic);
    snprintf(f->data, sizeof f->data, "%.*s", (int)n, data);
    f->delay = cfg->delay;
    snprintf(f->priority, sizeof f->priority, "%s", cfg->priority ? cfg->priority : "");
}

static toulmin_error *fake_publish(void *self, toulmin_context *ctx, const char *topic, const char *data, size_t n,
                                   const tangostd_queue_publish_config *cfg) {
    (void)ctx;
    fake_backend *f = self;
    record(f, NULL, topic, data, n, cfg);
    return f->err_msg ? toulmin_errorf("%s", f->err_msg) : NULL;
}

static toulmin_error *fake_publish_tx(void *self, toulmin_context *ctx, void *tx, const char *topic, const char *data,
                                      size_t n, const tangostd_queue_publish_config *cfg) {
    (void)ctx;
    fake_backend *f = self;
    record(f, tx, topic, data, n, cfg);
    return f->err_msg ? toulmin_errorf("%s", f->err_msg) : NULL;
}

static void fake_init(fake_backend *f) {
    memset(f, 0, sizeof *f);
    f->b = (tangostd_queue_backend){fake_publish, fake_publish_tx, f};
}

/* 핸들러 기록 */
typedef struct rec {
    char log[256];
    int calls;
    const char *fail; /* 있으면 이 메시지로 실패 */
    const char *tag;
} rec;

static toulmin_error *h_record(toulmin_context *ctx, const char *msg, size_t n, void *ud) {
    (void)ctx;
    rec *r = ud;
    r->calls++;
    size_t l = strlen(r->log);
    snprintf(r->log + l, sizeof r->log - l, "%s%s%.*s", l ? "," : "", r->tag ? r->tag : "", (int)n, msg ? msg : "");
    return r->fail ? toulmin_errorf("%s", r->fail) : NULL;
}

static toulmin_spec *in_val(const char *name, toulmin_value *v) { return toulmin_in_spec_value(name, v); }
static toulmin_spec *in_str(const char *name, const char *v) { return in_val(name, toulmin_value_string(v)); }

static void free_specs(toulmin_spec **s, size_t n) {
    for (size_t i = 0; i < n; i++) toulmin_spec_free(s[i]);
}

static bool err_msg_is(toulmin_error *e, const char *msg) {
    bool ok = e && strcmp(toulmin_error_message(e), msg) == 0;
    toulmin_error_free(e);
    return ok;
}

static bool err_type_is(toulmin_error *e, const char *type) {
    bool ok = e && toulmin_error_as(e, type) != NULL;
    toulmin_error_free(e);
    return ok;
}

static bool take_err(toulmin_error *e) {
    bool had = e != NULL;
    toulmin_error_free(e);
    return had;
}

/* TestFuncs */
static void test_funcs(void) {
    toulmin_error *e = toulmin_registry_check(&tangostd_queue_funcs, "src/queue");
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    toulmin_error_free(e);
}

/* TestApplyPublishOpts (옵션 함수 대신 설정 구조체) */
static void test_apply_publish_config(void) {
    tangostd_queue_publish_config c = tangostd__queue_apply_publish_config(NULL);
    ASSERT_TRUE(c.delay == 0);
    ASSERT_STR_EQ(c.priority, "normal");
    tangostd_queue_publish_config in = {10, "low"};
    c = tangostd__queue_apply_publish_config(&in);
    ASSERT_TRUE(c.delay == 10);
    ASSERT_STR_EQ(c.priority, "low");
}

/* TestClose (빈 상태에서도 안전, 상태를 비운다; Start 부분은 옮기지 않음) */
static void test_close(void) {
    ASSERT_NULL(tangostd_queue_close());
    fake_backend fb;
    fake_init(&fb);
    tangostd_queue_set_backend(&fb.b);
    rec r = {0};
    ASSERT_NULL(tangostd_queue_subscribe("t", h_record, &r));
    ASSERT_NULL(tangostd_queue_close());
    ASSERT_TRUE(!tangostd__queue.inited && !tangostd__queue.has_handlers && tangostd__queue.backend == NULL &&
                tangostd__queue.n_topics == 0);
}

/* TestDispatchMessage */
static void test_dispatch_message(void) {
    tangostd_queue_close();
    ASSERT_NULL(tangostd_queue_init(NULL, "memory"));
    rec ok = {0}, fail = {.fail = "boom"};
    tangostd_queue_subscribe("ok", h_record, &ok);
    tangostd_queue_subscribe("fail", h_record, &fail);
    ASSERT_STR_EQ(tangostd__queue_dispatch_message(NULL, "none", NULL, 0), "done");
    ASSERT_STR_EQ(tangostd__queue_dispatch_message(NULL, "ok", "m", 1), "done");
    ASSERT_STR_EQ(ok.log, "m");
    ASSERT_STR_EQ(tangostd__queue_dispatch_message(NULL, "fail", NULL, 0), "failed");
    tangostd_queue_close();
}

/* TestInit */
static void test_init(void) {
    tangostd_queue_close();
    ASSERT_TRUE(err_msg_is(tangostd_queue_init(NULL, "postgres"),
                           "queue: Init only accepts \"memory\"; use SetBackend for durable backends"));
    ASSERT_FALSE(tangostd__queue.inited);
    ASSERT_NULL(tangostd_queue_init(NULL, "memory"));
    ASSERT_TRUE(tangostd__queue.inited && tangostd__queue.has_handlers && tangostd__queue.backend != NULL);
    tangostd_queue_close();
}

/* TestMemoryBackendPublish */
static void test_memory_backend_publish(void) {
    tangostd_queue_close();
    ASSERT_NULL(tangostd_queue_init(NULL, "memory"));
    const tangostd_queue_backend *m = tangostd__queue_new_memory_backend();
    tangostd_queue_publish_config cfg = {0, NULL};
    ASSERT_NULL(m->publish(m->self, NULL, "none", NULL, 0, &cfg));
    rec r1 = {.tag = "1:"}, r2 = {.tag = "2", .fail = "boom"}, r3 = {.tag = "3"};
    tangostd_queue_subscribe("t", h_record, &r1);
    tangostd_queue_subscribe("t", h_record, &r2);
    tangostd_queue_subscribe("t", h_record, &r3);
    tangostd_queue_publish_config c2 = {30, "high"};
    ASSERT_TRUE(err_msg_is(m->publish(m->self, NULL, "t", "m", 1, &c2), "boom"));
    ASSERT_STR_EQ(r1.log, "1:m");
    ASSERT_TRUE(r1.calls == 1 && r2.calls == 1 && r3.calls == 0);
    tangostd_queue_close();
}

/* TestMemoryBackendPublishTx / TestNewMemoryBackend */
static void test_memory_backend_publish_tx(void) {
    const tangostd_queue_backend *m = tangostd__queue_new_memory_backend();
    ASSERT_NOT_NULL(m);
    ASSERT_PTR_EQ(m, tangostd__queue_new_memory_backend());
    tangostd_queue_publish_config cfg = {0, "normal"};
    toulmin_error *e = m->publish_tx(m->self, NULL, NULL, "t", NULL, 0, &cfg);
    ASSERT_STR_EQ(e ? toulmin_error_message(e) : NULL, "queue: tx-bound publish not supported by current backend");
    ASSERT_TRUE(err_type_is(e, TANGOSTD_QUEUE_ERR_TX_UNSUPPORTED));
}

/* TestPublish */
static void test_publish(void) {
    toulmin_context *ctx = toulmin_map_context_create();
    tangostd_queue_close();
    toulmin_spec *s0[2] = {in_str("topic", "t"), in_str("payload", "data")};
    toulmin_error *e = tangostd_queue_publish(ctx, s0, 2, NULL);
    ASSERT_STR_EQ(e ? toulmin_error_message(e) : NULL, "queue: not initialized, call Init first");
    ASSERT_TRUE(err_type_is(e, TANGOSTD_QUEUE_ERR_NOT_INITIALIZED));

    ASSERT_NULL(tangostd_queue_init(NULL, "memory"));
    rec a = {0}, b = {0};
    tangostd_queue_subscribe("topic.a", h_record, &a);
    tangostd_queue_subscribe("topic.b", h_record, &b);
    toulmin_value *m = toulmin_value_map();
    toulmin_value_map_set(m, "hello", toulmin_value_string("world"));
    toulmin_spec *s1[2] = {in_str("topic", "topic.a"), in_val("payload", m)};
    ASSERT_FALSE(take_err(tangostd_queue_publish(ctx, s1, 2, NULL)));
    toulmin_spec *s2[4] = {in_str("topic", "topic.b"), in_str("payload", "beta"), in_val("delay", toulmin_value_int(30)),
                           in_str("priority", "high")};
    ASSERT_FALSE(take_err(tangostd_queue_publish(ctx, s2, 4, NULL)));
    ASSERT_STR_EQ(a.log, "{\"hello\":\"world\"}");
    ASSERT_STR_EQ(b.log, "\"beta\"");
    toulmin_spec *s3[2] = {in_str("topic", "no.subscriber"), in_str("payload", "x")};
    ASSERT_FALSE(take_err(tangostd_queue_publish(ctx, s3, 2, NULL)));
    rec f = {.fail = "boom"};
    tangostd_queue_subscribe("fail", h_record, &f);
    toulmin_spec *s4[2] = {in_str("topic", "fail"), in_val("payload", toulmin_value_int(1))};
    ASSERT_TRUE(err_msg_is(tangostd_queue_publish(ctx, s4, 2, NULL), "boom"));

    /* 입력 오류: topic 없음, payload 없음, delay 형, priority 형, 직렬화 실패, null payload */
    toulmin_spec *b1[1] = {in_str("payload", "x")};
    ASSERT_TRUE(take_err(tangostd_queue_publish(ctx, b1, 1, NULL)));
    toulmin_spec *b2[1] = {in_str("topic", "t")};
    ASSERT_TRUE(take_err(tangostd_queue_publish(ctx, b2, 1, NULL)));
    toulmin_spec *b3[3] = {in_str("topic", "t"), in_str("payload", "x"), in_str("delay", "30")};
    ASSERT_TRUE(take_err(tangostd_queue_publish(ctx, b3, 3, NULL)));
    toulmin_spec *b4[3] = {in_str("topic", "t"), in_str("payload", "x"), in_val("priority", toulmin_value_int(1))};
    ASSERT_TRUE(take_err(tangostd_queue_publish(ctx, b4, 3, NULL)));
    toulmin_spec *b5[2] = {in_str("topic", "t"), in_val("payload", toulmin_value_ptr("chan int", NULL, NULL))};
    ASSERT_TRUE(take_err(tangostd_queue_publish(ctx, b5, 2, NULL)));
    toulmin_spec *b6[2] = {in_str("topic", "t"), in_val("payload", toulmin_value_nil())};
    ASSERT_TRUE(take_err(tangostd_queue_publish(ctx, b6, 2, NULL)));

    fake_backend fb;
    fake_init(&fb);
    tangostd_queue_set_backend(&fb.b);
    toulmin_spec *s5[4] = {in_str("topic", "t"), in_str("payload", "x"), in_val("delay", toulmin_value_int(30)),
                           in_str("priority", "low")};
    ASSERT_FALSE(take_err(tangostd_queue_publish(ctx, s5, 4, NULL)));
    ASSERT_STR_EQ(fb.topic, "t");
    ASSERT_STR_EQ(fb.data, "\"x\"");
    ASSERT_TRUE(fb.delay == 30);
    ASSERT_STR_EQ(fb.priority, "low");
    toulmin_spec *s6[2] = {in_str("topic", "t"), in_val("payload", toulmin_value_int(1))};
    ASSERT_FALSE(take_err(tangostd_queue_publish(ctx, s6, 2, NULL)));
    ASSERT_STR_EQ(fb.data, "1");
    ASSERT_TRUE(fb.delay == 0);
    ASSERT_STR_EQ(fb.priority, "normal");

    free_specs(s0, 2);
    free_specs(s1, 2);
    free_specs(s2, 4);
    free_specs(s3, 2);
    free_specs(s4, 2);
    free_specs(b1, 1);
    free_specs(b2, 1);
    free_specs(b3, 3);
    free_specs(b4, 3);
    free_specs(b5, 2);
    free_specs(b6, 2);
    free_specs(s5, 4);
    free_specs(s6, 2);
    tangostd_queue_close();
    toulmin_map_context_destroy(ctx);
}

/* TestPublishTx */
static void test_publish_tx(void) {
    tangostd_queue_close();
    toulmin_value *m = toulmin_value_map();
    toulmin_value_map_set(m, "k", toulmin_value_string("v"));
    ASSERT_TRUE(err_type_is(tangostd_queue_publish_tx(NULL, NULL, "t", m, NULL), TANGOSTD_QUEUE_ERR_NOT_INITIALIZED));
    ASSERT_NULL(tangostd_queue_init(NULL, "memory"));
    ASSERT_TRUE(err_type_is(tangostd_queue_publish_tx(NULL, NULL, "t", m, NULL), TANGOSTD_QUEUE_ERR_TX_UNSUPPORTED));
    toulmin_value *ch = toulmin_value_ptr("chan int", NULL, NULL);
    ASSERT_TRUE(take_err(tangostd_queue_publish_tx(NULL, NULL, "t", ch, NULL)));

    fake_backend fb;
    fake_init(&fb);
    tangostd_queue_set_backend(&fb.b);
    static char tx1[] = "tx1";
    toulmin_value *seven = toulmin_value_int(7);
    tangostd_queue_publish_config cfg = {5, "high"};
    ASSERT_FALSE(take_err(tangostd_queue_publish_tx(NULL, tx1, "order.created", seven, &cfg)));
    ASSERT_PTR_EQ(fb.tx, tx1);
    ASSERT_STR_EQ(fb.topic, "order.created");
    ASSERT_STR_EQ(fb.data, "7");
    ASSERT_TRUE(fb.delay == 5);
    ASSERT_STR_EQ(fb.priority, "high");
    toulmin_value_release(seven);
    toulmin_value_release(ch);
    toulmin_value_release(m);
    tangostd_queue_close();
}

/* TestPublishWithTx */
static void test_publish_with_tx(void) {
    static char tx1[] = "tx1";
    toulmin_spec *specs[4] = {in_str("topic", "order.created"), in_val("payload", toulmin_value_int(7)),
                              in_val("delay", toulmin_value_int(5)), in_str("priority", "high")};
    toulmin_context *base = toulmin_map_context_create();
    tangostd_queue_tx_context txc, notx;
    toulmin_context *tx_ctx = tangostd_queue_with_tx(&txc, base, tx1);
    tangostd_queue_close();

    ASSERT_NULL(tangostd_queue_init(NULL, "memory"));
    rec r = {0};
    tangostd_queue_subscribe("order.created", h_record, &r);
    ASSERT_TRUE(err_type_is(tangostd_queue_publish(tx_ctx, specs, 4, NULL), TANGOSTD_QUEUE_ERR_TX_UNSUPPORTED));
    ASSERT_TRUE(r.calls == 0);
    toulmin_context *no_tx = tangostd_queue_with_tx(&notx, base, NULL);
    ASSERT_FALSE(take_err(tangostd_queue_publish(no_tx, specs, 4, NULL)));
    ASSERT_TRUE(r.calls == 1);

    fake_backend fb;
    fake_init(&fb);
    tangostd_queue_set_backend(&fb.b);
    ASSERT_FALSE(take_err(tangostd_queue_publish(tx_ctx, specs, 4, NULL)));
    ASSERT_PTR_EQ(fb.tx, tx1);
    ASSERT_STR_EQ(fb.topic, "order.created");
    ASSERT_STR_EQ(fb.data, "7");
    ASSERT_TRUE(fb.delay == 5);
    ASSERT_STR_EQ(fb.priority, "high");
    fake_backend fb2;
    fake_init(&fb2);
    tangostd_queue_set_backend(&fb2.b);
    ASSERT_FALSE(take_err(tangostd_queue_publish(base, specs, 4, NULL)));
    ASSERT_NULL(fb2.tx);
    ASSERT_STR_EQ(fb2.data, "7");
    fb2.err_msg = "tx down";
    ASSERT_TRUE(err_msg_is(tangostd_queue_publish(tx_ctx, specs, 4, NULL), "tx down"));
    ASSERT_PTR_EQ(fb2.tx, tx1);

    free_specs(specs, 4);
    tangostd_queue_close();
    toulmin_map_context_destroy(base);
}

/* TestSetBackend */
static void test_set_backend(void) {
    tangostd_queue_close();
    fake_backend fb, fb2;
    fake_init(&fb);
    fake_init(&fb2);
    tangostd_queue_set_backend(&fb.b);
    ASSERT_TRUE(tangostd__queue.inited && tangostd__queue.backend == &fb.b && tangostd__queue.has_handlers);
    rec r = {0};
    ASSERT_NULL(tangostd_queue_subscribe("t", h_record, &r));
    tangostd_queue_set_backend(&fb2.b);
    tangostd__queue_topic *t = tangostd__queue_find_topic("t");
    ASSERT_TRUE(t && t->n == 1);
    tangostd_queue_close();
}

/* TestSubscribe (+ Init 전 Subscribe는 오류: Go는 panic) */
static void test_subscribe(void) {
    tangostd_queue_close();
    rec r = {0};
    ASSERT_TRUE(err_type_is(tangostd_queue_subscribe("t", h_record, &r), TANGOSTD_QUEUE_ERR_NOT_INITIALIZED));
    ASSERT_NULL(tangostd_queue_init(NULL, "memory"));
    rec r1 = {.tag = "1"}, r2 = {.tag = "2"};
    tangostd_queue_subscribe("t", h_record, &r1);
    tangostd_queue_subscribe("t", h_record, &r2);
    tangostd__queue_topic *t = tangostd__queue_find_topic("t");
    ASSERT_TRUE(t && t->n == 2);
    ASSERT_PTR_EQ(t ? t->handlers[0].user_data : NULL, &r1);
    ASSERT_PTR_EQ(t ? t->handlers[1].user_data : NULL, &r2);
    tangostd_queue_close();
}

/* TestWithTx */
static void test_with_tx(void) {
    static char tx1[] = "tx1";
    toulmin_context *base = toulmin_map_context_create();
    tangostd_queue_tx_context a, b;
    toulmin_context *c = tangostd_queue_with_tx(&a, base, tx1);
    ASSERT_PTR_EQ(((tangostd_queue_tx_context *)c)->tx, tx1);
    ASSERT_TRUE(base->get != c->get);
    toulmin_context *cleared = tangostd_queue_with_tx(&b, c, NULL);
    ASSERT_NULL(((tangostd_queue_tx_context *)cleared)->tx);
    /* get/set은 base에 넘긴다 */
    static int v = 1;
    cleared->set(cleared, "k", &v);
    ASSERT_PTR_EQ(base->get(base, "k"), &v);
    ASSERT_PTR_EQ(cleared->get(cleared, "k"), &v);
    toulmin_map_context_destroy(base);
}

void run_tests(void) {
    test_funcs();
    test_apply_publish_config();
    test_close();
    test_dispatch_message();
    test_init();
    test_memory_backend_publish();
    test_memory_backend_publish_tx();
    test_publish();
    test_publish_tx();
    test_publish_with_tx();
    test_set_backend();
    test_subscribe();
    test_with_tx();
}
