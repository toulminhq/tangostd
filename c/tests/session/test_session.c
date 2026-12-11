#define _POSIX_C_SOURCE 200809L
#include <tangostd/session.h>
#include <tangostd/errors.h>

#include <stdlib.h>
#include <time.h>

#include "../../src/session/session_internal.h"
#include "test.h"

#define MINUTE 60000000000LL
#define SECOND 1000000000LL

static toulmin_spec *in_str(const char *name, const char *v) { return toulmin_in_spec_value(name, toulmin_value_string(v)); }
static toulmin_spec *in_int(const char *name, int64_t v) { return toulmin_in_spec_value(name, toulmin_value_int(v)); }

static toulmin_context *new_ctx(void) {
    toulmin_context *ctx = toulmin_map_context_create();
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    return ctx;
}

static void mset(tangostd_session_model *m, const char *key, toulmin_value *v, int64_t ttl) {
    toulmin_error *e = m->set(m->self, NULL, key, v, ttl);
    toulmin_error_free(e);
    toulmin_value_release(v);
}

/* get 결과가 문자열이면 그 값을 복사해 돌려준다(아니면 NULL) */
static char *mget_str(tangostd_session_model *m, const char *key, bool *found, toulmin_error **err) {
    toulmin_value *v = NULL;
    *err = m->get(m->self, NULL, key, found, &v);
    char *s = NULL;
    if (v && toulmin_value_kind_of(v) == TOULMIN_VALUE_STRING) {
        size_t n;
        const char *p = toulmin_value_as_string(v, &n);
        s = strdup(p);
    }
    toulmin_value_release(v);
    return s;
}

static void destroy(tangostd_session_model *m) { m->destroy(m->self); }

/* errModel — Get만 실패하는 시험용 모델 */
static toulmin_error *err_get(void *self, toulmin_context *ctx, const char *key, bool *found, toulmin_value **out) {
    (void)self, (void)ctx, (void)key, (void)out;
    *found = false;
    return toulmin_errorf("session down");
}
static tangostd_session_model err_model = {NULL, err_get, NULL, NULL, NULL};

/* TestFuncs */
static void test_funcs(void) {
    toulmin_error *e = toulmin_registry_check(&tangostd_session_funcs, "src/session");
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    toulmin_error_free(e);
}

/* TestInit */
static void test_init(void) {
    tangostd_session_model *m = tangostd_session_new_memory_session();
    tangostd_session_init(m);
    toulmin_error *e;
    ASSERT_PTR_EQ(tangostd__session_require_model(&e), m);
    tangostd_session_init(NULL);
    destroy(m);
}

/* TestRequireModel */
static void test_require_model(void) {
    tangostd_session_init(NULL);
    toulmin_error *e = NULL;
    ASSERT_NULL(tangostd__session_require_model(&e));
    ASSERT_NOT_NULL(e);
    toulmin_error_free(e);
    tangostd_session_model *m = tangostd_session_new_memory_session();
    tangostd_session_init(m);
    tangostd_session_model *got = tangostd__session_require_model(&e);
    ASSERT_TRUE(got == m && e == NULL);
    tangostd_session_init(NULL);
    destroy(m);
}

/* TestDelete */
static void test_delete(void) {
    tangostd_session_model *m = tangostd_session_new_memory_session();
    tangostd_session_init(m);
    mset(m, "k", toulmin_value_string("v"), MINUTE);
    toulmin_context *ctx = new_ctx();
    toulmin_spec *key = in_str("key", "k");
    toulmin_error *err = tangostd_session_delete(ctx, &key, 1, NULL);
    ASSERT_NULL(err);
    toulmin_error_free(err);
    bool found = true;
    char *got = mget_str(m, "k", &found, &err);
    ASSERT_FALSE(found);
    free(got);
    toulmin_error_free(err);
    err = tangostd_session_delete(ctx, NULL, 0, NULL);
    ASSERT_NOT_NULL(err);
    toulmin_error_free(err);
    tangostd_session_init(NULL);
    err = tangostd_session_delete(ctx, &key, 1, NULL);
    ASSERT_NOT_NULL(err);
    toulmin_error_free(err);
    toulmin_spec_free(key);
    toulmin_map_context_destroy(ctx);
    destroy(m);
}

/* TestGet */
static void test_get(void) {
    tangostd_session_model *m = tangostd_session_new_memory_session();
    tangostd_session_init(m);
    mset(m, "live", toulmin_value_string("v"), MINUTE);
    mset(m, "blank", toulmin_value_string(""), MINUTE);
    mset(m, "old", toulmin_value_string("v"), -SECOND);
    toulmin_value *obj = toulmin_value_map();
    toulmin_value_map_set(obj, "a", toulmin_value_int(1));
    mset(m, "obj", obj, MINUTE);
    const char *path[] = {"stored"};
    toulmin_spec *out = toulmin_out_spec("value", path, 1);
    struct { const char *key; const char *want; bool written, not_found; } cases[] = {
        {"live", "v", true, false},
        {"blank", "", true, false},
        {"old", NULL, false, true},
        {"none", NULL, false, true},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        toulmin_context *ctx = new_ctx();
        toulmin_spec *s[2] = {in_str("key", cases[i].key), out};
        toulmin_error *err = tangostd_session_get(ctx, s, 2, NULL);
        tangostd_service_error *se = tangostd_errors_as_service_error(err);
        bool is_not_found = se && se->status == 404 && strcmp(se->code, "not_found") == 0;
        ASSERT_TRUE(is_not_found == cases[i].not_found);
        ASSERT_FALSE(err != NULL && !is_not_found);
        toulmin_error_free(err);
        toulmin_value *got = ctx->get(ctx, "stored");
        ASSERT_TRUE((got != NULL) == cases[i].written);
        if (cases[i].written) ASSERT_STR_EQ(got ? toulmin_value_as_string(got, NULL) : NULL, cases[i].want);
        toulmin_spec_free(s[0]);
        toulmin_map_context_destroy(ctx);
    }
    toulmin_context *ctx = new_ctx();
    toulmin_spec *key = in_str("key", "live");
    toulmin_error *err = tangostd_session_get(ctx, &out, 1, NULL);
    ASSERT_NOT_NULL(err);
    toulmin_error_free(err);
    toulmin_spec *s[2] = {in_str("key", "obj"), out};
    err = tangostd_session_get(ctx, s, 2, NULL);
    ASSERT_STR_EQ(toulmin_error_message(err), "json: cannot unmarshal object into Go value of type string");
    toulmin_error_free(err);
    toulmin_spec_free(s[0]);
    toulmin_spec *ko[2] = {key, out};
    tangostd_session_init(&err_model);
    err = tangostd_session_get(ctx, ko, 2, NULL);
    ASSERT_STR_EQ(toulmin_error_message(err), "session down");
    toulmin_error_free(err);
    tangostd_session_init(NULL);
    err = tangostd_session_get(ctx, ko, 2, NULL);
    ASSERT_NOT_NULL(err);
    toulmin_error_free(err);
    toulmin_spec_free(key);
    toulmin_spec_free(out);
    toulmin_map_context_destroy(ctx);
    destroy(m);
}

/* TestSet */
static void test_set(void) {
    tangostd_session_model *m = tangostd_session_new_memory_session();
    tangostd_session_init(m);
    toulmin_context *ctx = new_ctx();
    toulmin_spec *key = in_str("key", "k"), *value = in_str("value", "v"), *ttl = in_int("ttl", 60);
    toulmin_spec *all[3] = {key, value, ttl};
    toulmin_error *err = tangostd_session_set(ctx, all, 3, NULL);
    ASSERT_NULL(err);
    toulmin_error_free(err);
    bool found;
    char *got = mget_str(m, "k", &found, &err);
    ASSERT_STR_EQ(got, "v");
    free(got);
    toulmin_error_free(err);
    toulmin_spec *missing[3][2] = {{value, ttl}, {key, ttl}, {key, value}};
    for (int i = 0; i < 3; i++) {
        err = tangostd_session_set(ctx, missing[i], 2, NULL);
        ASSERT_NOT_NULL(err);
        toulmin_error_free(err);
    }
    tangostd_session_init(NULL);
    err = tangostd_session_set(ctx, all, 3, NULL);
    ASSERT_NOT_NULL(err);
    toulmin_error_free(err);
    toulmin_spec_free(key);
    toulmin_spec_free(value);
    toulmin_spec_free(ttl);
    toulmin_map_context_destroy(ctx);
    destroy(m);
}

/* TestMemorySessionDelete */
static void test_memory_session_delete(void) {
    tangostd_session_model *m = tangostd_session_new_memory_session();
    mset(m, "k", toulmin_value_string("v"), MINUTE);
    toulmin_error *err = m->del(m->self, NULL, "k");
    ASSERT_NULL(err);
    bool found = true;
    char *got = mget_str(m, "k", &found, &err);
    ASSERT_FALSE(found);
    free(got);
    toulmin_error_free(err);
    err = m->del(m->self, NULL, "none");
    ASSERT_NULL(err);
    destroy(m);
}

/* TestMemorySessionGet */
static void test_memory_session_get(void) {
    tangostd_session_model *m = tangostd_session_new_memory_session();
    mset(m, "live", toulmin_value_string("v"), MINUTE);
    mset(m, "blank", toulmin_value_string(""), MINUTE);
    mset(m, "old", toulmin_value_string("v"), -SECOND);
    bool found;
    toulmin_error *err;
    char *got = mget_str(m, "live", &found, &err);
    ASSERT_TRUE(found && err == NULL);
    ASSERT_STR_EQ(got, "v");
    free(got);
    got = mget_str(m, "blank", &found, &err);
    ASSERT_TRUE(found && err == NULL);
    ASSERT_STR_EQ(got, "");
    free(got);
    /* 없거나 만료되면 found = false, dst(*out)는 건드리지 않는다 */
    toulmin_value *keep = toulmin_value_string("keep"), *dst = keep;
    err = m->get(m->self, NULL, "old", &found, &dst);
    ASSERT_TRUE(!found && err == NULL && dst == keep);
    err = m->get(m->self, NULL, "none", &found, &dst);
    ASSERT_TRUE(!found && err == NULL && dst == keep);
    toulmin_value_release(keep);
    destroy(m);
}

/* TestMemorySessionSet */
static void test_memory_session_set(void) {
    tangostd_session_model *m = tangostd_session_new_memory_session();
    toulmin_value *obj = toulmin_value_map();
    toulmin_value_map_set(obj, "a", toulmin_value_int(1));
    toulmin_error *err = m->set(m->self, NULL, "k", obj, MINUTE);
    ASSERT_NULL(err);
    toulmin_value_release(obj);
    bool found;
    toulmin_value *got = NULL, *a = NULL;
    err = m->get(m->self, NULL, "k", &found, &got);
    ASSERT_TRUE(found && err == NULL);
    ASSERT_TRUE(toulmin_value_map_get(got, "a", &a) && toulmin_value_kind_of(a) == TOULMIN_VALUE_INT &&
                toulmin_value_as_int(a) == 1);
    toulmin_value_release(got);
    /* make(chan int) 대신 JSON으로 인코딩할 수 없는 PTR 값 */
    toulmin_value *bad = toulmin_value_ptr("chan int", NULL, NULL);
    err = m->set(m->self, NULL, "bad", bad, MINUTE);
    ASSERT_STR_EQ(toulmin_error_message(err), "json: unsupported type: chan int");
    toulmin_error_free(err);
    toulmin_value_release(bad);
    destroy(m);
}

/* TestNewMemorySession */
static void test_new_memory_session(void) {
    tangostd_session_model *m = tangostd_session_new_memory_session();
    bool found = true;
    toulmin_error *err;
    char *got = mget_str(m, "none", &found, &err);
    ASSERT_TRUE(!found && err == NULL && got == NULL);
    destroy(m);
}

/* TestMemorySession_Expiry */
static void test_memory_session_expiry(void) {
    tangostd_session_model *c = tangostd_session_new_memory_session();
    toulmin_value *v = toulmin_value_string("data");
    toulmin_error *err = c->set(c->self, NULL, "k2", v, 1000000LL);
    toulmin_value_release(v);
    ASSERT_NULL(err);
    struct timespec ts = {0, 5000000L};
    nanosleep(&ts, NULL);
    bool found = true;
    char *got = mget_str(c, "k2", &found, &err);
    ASSERT_NULL(err);
    ASSERT_FALSE(found);
    free(got);
    destroy(c);
}

/* TestMemorySession_SetGetDelete */
static void test_memory_session_set_get_delete(void) {
    tangostd_session_model *c = tangostd_session_new_memory_session();
    toulmin_value *v = toulmin_value_string("hello");
    toulmin_error *err = c->set(c->self, NULL, "k1", v, 10 * SECOND);
    toulmin_value_release(v);
    ASSERT_NULL(err);
    bool found;
    char *got = mget_str(c, "k1", &found, &err);
    ASSERT_NULL(err);
    ASSERT_TRUE(found);
    ASSERT_STR_EQ(got, "hello");
    free(got);
    err = c->del(c->self, NULL, "k1");
    ASSERT_NULL(err);
    got = mget_str(c, "k1", &found, &err);
    ASSERT_NULL(err);
    ASSERT_FALSE(found);
    free(got);
    destroy(c);
}

/* TestMemorySession_SetOverwrite */
static void test_memory_session_set_overwrite(void) {
    tangostd_session_model *c = tangostd_session_new_memory_session();
    mset(c, "k3", toulmin_value_string("v1"), 10 * SECOND);
    mset(c, "k3", toulmin_value_string("v2"), 10 * SECOND);
    bool found;
    toulmin_error *err;
    char *got = mget_str(c, "k3", &found, &err);
    ASSERT_STR_EQ(got, "v2");
    free(got);
    toulmin_error_free(err);
    destroy(c);
}

/* TestMemorySession_StructValue */
static void test_memory_session_struct_value(void) {
    tangostd_session_model *s = tangostd_session_new_memory_session();
    toulmin_value *data = toulmin_value_map();
    toulmin_value_map_set(data, "user", toulmin_value_string("alice"));
    toulmin_value_map_set(data, "role", toulmin_value_string("admin"));
    toulmin_error *err = s->set(s->self, NULL, "k4", data, 10 * SECOND);
    toulmin_value_release(data);
    ASSERT_NULL(err);
    bool found = false;
    toulmin_value *val = NULL, *user = NULL, *role = NULL;
    err = s->get(s->self, NULL, "k4", &found, &val);
    ASSERT_NULL(err);
    ASSERT_TRUE(found);
    ASSERT_TRUE(toulmin_value_map_get(val, "user", &user) && toulmin_value_map_get(val, "role", &role));
    ASSERT_STR_EQ(toulmin_value_as_string(user, NULL), "alice");
    ASSERT_STR_EQ(toulmin_value_as_string(role, NULL), "admin");
    toulmin_value_release(val);
    destroy(s);
}

void run_tests(void) {
    test_memory_session_struct_value();
    test_funcs();
    test_init();
    test_require_model();
    test_delete();
    test_get();
    test_set();
    test_memory_session_delete();
    test_memory_session_get();
    test_memory_session_set();
    test_new_memory_session();
    test_memory_session_expiry();
    test_memory_session_set_get_delete();
    test_memory_session_set_overwrite();
}
