#define _POSIX_C_SOURCE 200809L
#include <tangstd/queue.h>

#include <stdlib.h>

#include "../../src/queue/queue_internal.h"
#include "test.h"

/* fakeBackend — 마지막 발행을 기록하고 정해 둔 오류를 돌려준다(err는 매번 새로 만든다) */
typedef struct fake_backend {
    tangstd_queue_backend b;
    char topic[64];
    char data[256];
    void *tx;
    int delay;
    char priority[16];
    const char *err_msg;
} fake_backend;

static void record(fake_backend *f, void *tx, const char *topic, const char *data, size_t n,
                   const tangstd_queue_publish_config *cfg) {
    f->tx = tx;
    snprintf(f->topic, sizeof f->topic, "%s", topic);
    snprintf(f->data, sizeof f->data, "%.*s", (int)n, data);
    f->delay = cfg->delay;
    snprintf(f->priority, sizeof f->priority, "%s", cfg->priority ? cfg->priority : "");
}

static tangine_error *fake_publish(void *self, tangine_context *ctx, const char *topic, const char *data, size_t n,
                                   const tangstd_queue_publish_config *cfg) {
    (void)ctx;
    fake_backend *f = self;
    record(f, NULL, topic, data, n, cfg);
    return f->err_msg ? tangine_errorf("%s", f->err_msg) : NULL;
}

static tangine_error *fake_publish_tx(void *self, tangine_context *ctx, void *tx, const char *topic, const char *data,
                                      size_t n, const tangstd_queue_publish_config *cfg) {
    (void)ctx;
    fake_backend *f = self;
    record(f, tx, topic, data, n, cfg);
    return f->err_msg ? tangine_errorf("%s", f->err_msg) : NULL;
}

static void fake_init(fake_backend *f) {
    memset(f, 0, sizeof *f);
    f->b = (tangstd_queue_backend){fake_publish, fake_publish_tx, f};
}

/* 핸들러 기록 */
typedef struct rec {
    char log[256];
    int calls;
    const char *fail; /* 있으면 이 메시지로 실패 */
    const char *tag;
} rec;

static tangine_error *h_record(tangine_context *ctx, const char *msg, size_t n, void *ud) {
    (void)ctx;
    rec *r = ud;
    r->calls++;
    size_t l = strlen(r->log);
    snprintf(r->log + l, sizeof r->log - l, "%s%s%.*s", l ? "," : "", r->tag ? r->tag : "", (int)n, msg ? msg : "");
    return r->fail ? tangine_errorf("%s", r->fail) : NULL;
}

static tangine_spec *in_val(const char *name, tangine_value *v) { return tangine_in_spec_value(name, v); }
static tangine_spec *in_str(const char *name, const char *v) { return in_val(name, tangine_value_string(v)); }

static void free_specs(tangine_spec **s, size_t n) {
    for (size_t i = 0; i < n; i++) tangine_spec_free(s[i]);
}

static bool err_msg_is(tangine_error *e, const char *msg) {
    bool ok = e && strcmp(tangine_error_message(e), msg) == 0;
    tangine_error_free(e);
    return ok;
}

static bool err_type_is(tangine_error *e, const char *type) {
    bool ok = e && tangine_error_as(e, type) != NULL;
    tangine_error_free(e);
    return ok;
}

static bool take_err(tangine_error *e) {
    bool had = e != NULL;
    tangine_error_free(e);
    return had;
}

/* TestFuncs */
static void test_funcs(void) {
    tangine_error *e = tangine_registry_check(&tangstd_queue_funcs, "src/queue");
    if (e) fprintf(stderr, "%s\n", tangine_error_message(e));
    ASSERT_NULL(e);
    tangine_error_free(e);
}

/* TestApplyPublishOpts (옵션 함수 대신 설정 구조체) */
static void test_apply_publish_config(void) {
    tangstd_queue_publish_config c = tangstd__queue_apply_publish_config(NULL);
    ASSERT_TRUE(c.delay == 0);
    ASSERT_STR_EQ(c.priority, "normal");
    tangstd_queue_publish_config in = {10, "low"};
    c = tangstd__queue_apply_publish_config(&in);
    ASSERT_TRUE(c.delay == 10);
    ASSERT_STR_EQ(c.priority, "low");
}

/* TestClose (빈 상태에서도 안전, 상태를 비운다; Start 부분은 옮기지 않음) */
static void test_close(void) {
    ASSERT_NULL(tangstd_queue_close());
    fake_backend fb;
    fake_init(&fb);
    tangstd_queue_set_backend(&fb.b);
    rec r = {0};
    ASSERT_NULL(tangstd_queue_subscribe("t", h_record, &r));
    ASSERT_NULL(tangstd_queue_close());
    ASSERT_TRUE(!tangstd__queue.inited && !tangstd__queue.has_handlers && tangstd__queue.backend == NULL &&
                tangstd__queue.n_topics == 0);
}

/* TestDispatchMessage */
static void test_dispatch_message(void) {
    tangstd_queue_close();
    ASSERT_NULL(tangstd_queue_init(NULL, "memory"));
    rec ok = {0}, fail = {.fail = "boom"};
    tangstd_queue_subscribe("ok", h_record, &ok);
    tangstd_queue_subscribe("fail", h_record, &fail);
    ASSERT_STR_EQ(tangstd__queue_dispatch_message(NULL, "none", NULL, 0), "done");
    ASSERT_STR_EQ(tangstd__queue_dispatch_message(NULL, "ok", "m", 1), "done");
    ASSERT_STR_EQ(ok.log, "m");
    ASSERT_STR_EQ(tangstd__queue_dispatch_message(NULL, "fail", NULL, 0), "failed");
    tangstd_queue_close();
}

/* TestInit */
static void test_init(void) {
    tangstd_queue_close();
    ASSERT_TRUE(err_msg_is(tangstd_queue_init(NULL, "postgres"),
                           "queue: Init only accepts \"memory\"; use SetBackend for durable backends"));
    ASSERT_FALSE(tangstd__queue.inited);
    ASSERT_NULL(tangstd_queue_init(NULL, "memory"));
    ASSERT_TRUE(tangstd__queue.inited && tangstd__queue.has_handlers && tangstd__queue.backend != NULL);
    tangstd_queue_close();
}

/* TestMemoryBackendPublish */
static void test_memory_backend_publish(void) {
    tangstd_queue_close();
    ASSERT_NULL(tangstd_queue_init(NULL, "memory"));
    const tangstd_queue_backend *m = tangstd__queue_new_memory_backend();
    tangstd_queue_publish_config cfg = {0, NULL};
    ASSERT_NULL(m->publish(m->self, NULL, "none", NULL, 0, &cfg));
    rec r1 = {.tag = "1:"}, r2 = {.tag = "2", .fail = "boom"}, r3 = {.tag = "3"};
    tangstd_queue_subscribe("t", h_record, &r1);
    tangstd_queue_subscribe("t", h_record, &r2);
    tangstd_queue_subscribe("t", h_record, &r3);
    tangstd_queue_publish_config c2 = {30, "high"};
    ASSERT_TRUE(err_msg_is(m->publish(m->self, NULL, "t", "m", 1, &c2), "boom"));
    ASSERT_STR_EQ(r1.log, "1:m");
    ASSERT_TRUE(r1.calls == 1 && r2.calls == 1 && r3.calls == 0);
    tangstd_queue_close();
}

/* TestMemoryBackendPublishTx / TestNewMemoryBackend */
static void test_memory_backend_publish_tx(void) {
    const tangstd_queue_backend *m = tangstd__queue_new_memory_backend();
    ASSERT_NOT_NULL(m);
    ASSERT_PTR_EQ(m, tangstd__queue_new_memory_backend());
    tangstd_queue_publish_config cfg = {0, "normal"};
    tangine_error *e = m->publish_tx(m->self, NULL, NULL, "t", NULL, 0, &cfg);
    ASSERT_STR_EQ(e ? tangine_error_message(e) : NULL, "queue: tx-bound publish not supported by current backend");
    ASSERT_TRUE(err_type_is(e, TANGSTD_QUEUE_ERR_TX_UNSUPPORTED));
}

/* TestPublish */
static void test_publish(void) {
    tangine_context *ctx = tangine_map_context_create();
    tangstd_queue_close();
    tangine_spec *s0[2] = {in_str("topic", "t"), in_str("payload", "data")};
    tangine_error *e = tangstd_queue_publish(ctx, s0, 2, NULL);
    ASSERT_STR_EQ(e ? tangine_error_message(e) : NULL, "queue: not initialized, call Init first");
    ASSERT_TRUE(err_type_is(e, TANGSTD_QUEUE_ERR_NOT_INITIALIZED));

    ASSERT_NULL(tangstd_queue_init(NULL, "memory"));
    rec a = {0}, b = {0};
    tangstd_queue_subscribe("topic.a", h_record, &a);
    tangstd_queue_subscribe("topic.b", h_record, &b);
    tangine_value *m = tangine_value_map();
    tangine_value_map_set(m, "hello", tangine_value_string("world"));
    tangine_spec *s1[2] = {in_str("topic", "topic.a"), in_val("payload", m)};
    ASSERT_FALSE(take_err(tangstd_queue_publish(ctx, s1, 2, NULL)));
    tangine_spec *s2[4] = {in_str("topic", "topic.b"), in_str("payload", "beta"), in_val("delay", tangine_value_int(30)),
                           in_str("priority", "high")};
    ASSERT_FALSE(take_err(tangstd_queue_publish(ctx, s2, 4, NULL)));
    ASSERT_STR_EQ(a.log, "{\"hello\":\"world\"}");
    ASSERT_STR_EQ(b.log, "\"beta\"");
    tangine_spec *s3[2] = {in_str("topic", "no.subscriber"), in_str("payload", "x")};
    ASSERT_FALSE(take_err(tangstd_queue_publish(ctx, s3, 2, NULL)));
    rec f = {.fail = "boom"};
    tangstd_queue_subscribe("fail", h_record, &f);
    tangine_spec *s4[2] = {in_str("topic", "fail"), in_val("payload", tangine_value_int(1))};
    ASSERT_TRUE(err_msg_is(tangstd_queue_publish(ctx, s4, 2, NULL), "boom"));

    /* 입력 오류: topic 없음, payload 없음, delay 형, priority 형, 직렬화 실패, null payload */
    tangine_spec *b1[1] = {in_str("payload", "x")};
    ASSERT_TRUE(take_err(tangstd_queue_publish(ctx, b1, 1, NULL)));
    tangine_spec *b2[1] = {in_str("topic", "t")};
    ASSERT_TRUE(take_err(tangstd_queue_publish(ctx, b2, 1, NULL)));
    tangine_spec *b3[3] = {in_str("topic", "t"), in_str("payload", "x"), in_str("delay", "30")};
    ASSERT_TRUE(take_err(tangstd_queue_publish(ctx, b3, 3, NULL)));
    tangine_spec *b4[3] = {in_str("topic", "t"), in_str("payload", "x"), in_val("priority", tangine_value_int(1))};
    ASSERT_TRUE(take_err(tangstd_queue_publish(ctx, b4, 3, NULL)));
    tangine_spec *b5[2] = {in_str("topic", "t"), in_val("payload", tangine_value_ptr("chan int", NULL, NULL))};
    ASSERT_TRUE(take_err(tangstd_queue_publish(ctx, b5, 2, NULL)));
    tangine_spec *b6[2] = {in_str("topic", "t"), in_val("payload", tangine_value_nil())};
    ASSERT_TRUE(take_err(tangstd_queue_publish(ctx, b6, 2, NULL)));

    fake_backend fb;
    fake_init(&fb);
    tangstd_queue_set_backend(&fb.b);
    tangine_spec *s5[4] = {in_str("topic", "t"), in_str("payload", "x"), in_val("delay", tangine_value_int(30)),
                           in_str("priority", "low")};
    ASSERT_FALSE(take_err(tangstd_queue_publish(ctx, s5, 4, NULL)));
    ASSERT_STR_EQ(fb.topic, "t");
    ASSERT_STR_EQ(fb.data, "\"x\"");
    ASSERT_TRUE(fb.delay == 30);
    ASSERT_STR_EQ(fb.priority, "low");
    tangine_spec *s6[2] = {in_str("topic", "t"), in_val("payload", tangine_value_int(1))};
    ASSERT_FALSE(take_err(tangstd_queue_publish(ctx, s6, 2, NULL)));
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
    tangstd_queue_close();
    tangine_map_context_destroy(ctx);
}

/* TestPublishTx */
static void test_publish_tx(void) {
    tangstd_queue_close();
    tangine_value *m = tangine_value_map();
    tangine_value_map_set(m, "k", tangine_value_string("v"));
    ASSERT_TRUE(err_type_is(tangstd_queue_publish_tx(NULL, NULL, "t", m, NULL), TANGSTD_QUEUE_ERR_NOT_INITIALIZED));
    ASSERT_NULL(tangstd_queue_init(NULL, "memory"));
    ASSERT_TRUE(err_type_is(tangstd_queue_publish_tx(NULL, NULL, "t", m, NULL), TANGSTD_QUEUE_ERR_TX_UNSUPPORTED));
    tangine_value *ch = tangine_value_ptr("chan int", NULL, NULL);
    ASSERT_TRUE(take_err(tangstd_queue_publish_tx(NULL, NULL, "t", ch, NULL)));

    fake_backend fb;
    fake_init(&fb);
    tangstd_queue_set_backend(&fb.b);
    static char tx1[] = "tx1";
    tangine_value *seven = tangine_value_int(7);
    tangstd_queue_publish_config cfg = {5, "high"};
    ASSERT_FALSE(take_err(tangstd_queue_publish_tx(NULL, tx1, "order.created", seven, &cfg)));
    ASSERT_PTR_EQ(fb.tx, tx1);
    ASSERT_STR_EQ(fb.topic, "order.created");
    ASSERT_STR_EQ(fb.data, "7");
    ASSERT_TRUE(fb.delay == 5);
    ASSERT_STR_EQ(fb.priority, "high");
    tangine_value_release(seven);
    tangine_value_release(ch);
    tangine_value_release(m);
    tangstd_queue_close();
}

/* TestPublishWithTx */
static void test_publish_with_tx(void) {
    static char tx1[] = "tx1";
    tangine_spec *specs[4] = {in_str("topic", "order.created"), in_val("payload", tangine_value_int(7)),
                              in_val("delay", tangine_value_int(5)), in_str("priority", "high")};
    tangine_context *base = tangine_map_context_create();
    tangstd_queue_tx_context txc, notx;
    tangine_context *tx_ctx = tangstd_queue_with_tx(&txc, base, tx1);
    tangstd_queue_close();

    ASSERT_NULL(tangstd_queue_init(NULL, "memory"));
    rec r = {0};
    tangstd_queue_subscribe("order.created", h_record, &r);
    ASSERT_TRUE(err_type_is(tangstd_queue_publish(tx_ctx, specs, 4, NULL), TANGSTD_QUEUE_ERR_TX_UNSUPPORTED));
    ASSERT_TRUE(r.calls == 0);
    tangine_context *no_tx = tangstd_queue_with_tx(&notx, base, NULL);
    ASSERT_FALSE(take_err(tangstd_queue_publish(no_tx, specs, 4, NULL)));
    ASSERT_TRUE(r.calls == 1);

    fake_backend fb;
    fake_init(&fb);
    tangstd_queue_set_backend(&fb.b);
    ASSERT_FALSE(take_err(tangstd_queue_publish(tx_ctx, specs, 4, NULL)));
    ASSERT_PTR_EQ(fb.tx, tx1);
    ASSERT_STR_EQ(fb.topic, "order.created");
    ASSERT_STR_EQ(fb.data, "7");
    ASSERT_TRUE(fb.delay == 5);
    ASSERT_STR_EQ(fb.priority, "high");
    fake_backend fb2;
    fake_init(&fb2);
    tangstd_queue_set_backend(&fb2.b);
    ASSERT_FALSE(take_err(tangstd_queue_publish(base, specs, 4, NULL)));
    ASSERT_NULL(fb2.tx);
    ASSERT_STR_EQ(fb2.data, "7");
    fb2.err_msg = "tx down";
    ASSERT_TRUE(err_msg_is(tangstd_queue_publish(tx_ctx, specs, 4, NULL), "tx down"));
    ASSERT_PTR_EQ(fb2.tx, tx1);

    free_specs(specs, 4);
    tangstd_queue_close();
    tangine_map_context_destroy(base);
}

/* TestSetBackend */
static void test_set_backend(void) {
    tangstd_queue_close();
    fake_backend fb, fb2;
    fake_init(&fb);
    fake_init(&fb2);
    tangstd_queue_set_backend(&fb.b);
    ASSERT_TRUE(tangstd__queue.inited && tangstd__queue.backend == &fb.b && tangstd__queue.has_handlers);
    rec r = {0};
    ASSERT_NULL(tangstd_queue_subscribe("t", h_record, &r));
    tangstd_queue_set_backend(&fb2.b);
    tangstd__queue_topic *t = tangstd__queue_find_topic("t");
    ASSERT_TRUE(t && t->n == 1);
    tangstd_queue_close();
}

/* TestSubscribe (+ Init 전 Subscribe는 오류: Go는 panic) */
static void test_subscribe(void) {
    tangstd_queue_close();
    rec r = {0};
    ASSERT_TRUE(err_type_is(tangstd_queue_subscribe("t", h_record, &r), TANGSTD_QUEUE_ERR_NOT_INITIALIZED));
    ASSERT_NULL(tangstd_queue_init(NULL, "memory"));
    rec r1 = {.tag = "1"}, r2 = {.tag = "2"};
    tangstd_queue_subscribe("t", h_record, &r1);
    tangstd_queue_subscribe("t", h_record, &r2);
    tangstd__queue_topic *t = tangstd__queue_find_topic("t");
    ASSERT_TRUE(t && t->n == 2);
    ASSERT_PTR_EQ(t ? t->handlers[0].user_data : NULL, &r1);
    ASSERT_PTR_EQ(t ? t->handlers[1].user_data : NULL, &r2);
    tangstd_queue_close();
}

/* TestWithTx */
static void test_with_tx(void) {
    static char tx1[] = "tx1";
    tangine_context *base = tangine_map_context_create();
    tangstd_queue_tx_context a, b;
    tangine_context *c = tangstd_queue_with_tx(&a, base, tx1);
    ASSERT_PTR_EQ(((tangstd_queue_tx_context *)c)->tx, tx1);
    ASSERT_TRUE(base->get != c->get);
    tangine_context *cleared = tangstd_queue_with_tx(&b, c, NULL);
    ASSERT_NULL(((tangstd_queue_tx_context *)cleared)->tx);
    /* get/set은 base에 넘긴다 */
    static int v = 1;
    cleared->set(cleared, "k", &v);
    ASSERT_PTR_EQ(base->get(base, "k"), &v);
    ASSERT_PTR_EQ(cleared->get(cleared, "k"), &v);
    tangine_map_context_destroy(base);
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
