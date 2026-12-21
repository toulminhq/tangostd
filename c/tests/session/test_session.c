#define _POSIX_C_SOURCE 200809L
#include <tangstd/session.h>

#include <stdlib.h>
#include <time.h>

#include "../../src/session/session_internal.h"
#include "test.h"

#define MINUTE 60000000000LL
#define SECOND 1000000000LL

static tangine_spec *in_str(const char *name, const char *v) { return tangine_in_spec_value(name, tangine_value_string(v)); }
static tangine_spec *in_int(const char *name, int64_t v) { return tangine_in_spec_value(name, tangine_value_int(v)); }

static tangine_context *new_ctx(void) {
    tangine_context *ctx = tangine_map_context_create();
    tangine_map_context_set_value_destructor(ctx, tangine_value_release);
    return ctx;
}

static void mset(tangstd_session_model *m, const char *key, tangine_value *v, int64_t ttl) {
    tangine_error *e = m->set(m->self, NULL, key, v, ttl);
    tangine_error_free(e);
    tangine_value_release(v);
}

/* get 결과가 문자열이면 그 값을 복사해 돌려준다(아니면 NULL) */
static char *mget_str(tangstd_session_model *m, const char *key, bool *found, tangine_error **err) {
    tangine_value *v = NULL;
    *err = m->get(m->self, NULL, key, found, &v);
    char *s = NULL;
    if (v && tangine_value_kind_of(v) == TANGINE_VALUE_STRING) {
        size_t n;
        const char *p = tangine_value_as_string(v, &n);
        s = strdup(p);
    }
    tangine_value_release(v);
    return s;
}

static void destroy(tangstd_session_model *m) { m->destroy(m->self); }

/* errModel — Get만 실패하는 시험용 모델 */
static tangine_error *err_get(void *self, tangine_context *ctx, const char *key, bool *found, tangine_value **out) {
    (void)self, (void)ctx, (void)key, (void)out;
    *found = false;
    return tangine_errorf("session down");
}
static tangstd_session_model err_model = {NULL, err_get, NULL, NULL, NULL};

/* TestFuncs */
static void test_funcs(void) {
    tangine_error *e = tangine_registry_check(&tangstd_session_funcs, "src/session");
    if (e) fprintf(stderr, "%s\n", tangine_error_message(e));
    ASSERT_NULL(e);
    tangine_error_free(e);
}

/* TestInit */
static void test_init(void) {
    tangstd_session_model *m = tangstd_session_new_memory_session();
    tangstd_session_init(m);
    tangine_error *e;
    ASSERT_PTR_EQ(tangstd__session_require_model(&e), m);
    tangstd_session_init(NULL);
    destroy(m);
}

/* TestRequireModel */
static void test_require_model(void) {
    tangstd_session_init(NULL);
    tangine_error *e = NULL;
    ASSERT_NULL(tangstd__session_require_model(&e));
    ASSERT_NOT_NULL(e);
    tangine_error_free(e);
    tangstd_session_model *m = tangstd_session_new_memory_session();
    tangstd_session_init(m);
    tangstd_session_model *got = tangstd__session_require_model(&e);
    ASSERT_TRUE(got == m && e == NULL);
    tangstd_session_init(NULL);
    destroy(m);
}

/* TestDelete */
static void test_delete(void) {
    tangstd_session_model *m = tangstd_session_new_memory_session();
    tangstd_session_init(m);
    mset(m, "k", tangine_value_string("v"), MINUTE);
    tangine_context *ctx = new_ctx();
    tangine_spec *key = in_str("key", "k");
    tangine_error *err = tangstd_session_delete(ctx, &key, 1, NULL);
    ASSERT_NULL(err);
    tangine_error_free(err);
    bool found = true;
    char *got = mget_str(m, "k", &found, &err);
    ASSERT_FALSE(found);
    free(got);
    tangine_error_free(err);
    err = tangstd_session_delete(ctx, NULL, 0, NULL);
    ASSERT_NOT_NULL(err);
    tangine_error_free(err);
    tangstd_session_init(NULL);
    err = tangstd_session_delete(ctx, &key, 1, NULL);
    ASSERT_NOT_NULL(err);
    tangine_error_free(err);
    tangine_spec_free(key);
    tangine_map_context_destroy(ctx);
    destroy(m);
}

/* TestGet */
static void test_get(void) {
    tangstd_session_model *m = tangstd_session_new_memory_session();
    tangstd_session_init(m);
    mset(m, "live", tangine_value_string("v"), MINUTE);
    mset(m, "blank", tangine_value_string(""), MINUTE);
    mset(m, "old", tangine_value_string("v"), -SECOND);
    tangine_value *obj = tangine_value_map();
    tangine_value_map_set(obj, "a", tangine_value_int(1));
    mset(m, "obj", obj, MINUTE);
    const char *path[] = {"stored"};
    tangine_spec *out = tangine_out_spec("value", path, 1);
    const char *flag_path[] = {"present"};
    tangine_spec *flag = tangine_out_spec("found", flag_path, 1);
    struct { const char *key; const char *want; bool found; } cases[] = {
        {"live", "v", true},
        {"old", "", false},
        {"blank", "", true},
        {"none", "", false},
    };
    tangine_context *reuse = new_ctx();
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        tangine_spec *s[] = {in_str("key", cases[i].key), out, flag};
        tangine_error *err = tangstd_session_get(reuse, s, 3, NULL);
        ASSERT_NULL(err);
        tangine_error_free(err);
        tangine_value *found = reuse->get(reuse, "present");
        ASSERT_TRUE(tangine_value_kind_of(found) == TANGINE_VALUE_BOOL);
        ASSERT_TRUE(tangine_value_as_bool(found) == cases[i].found);
        ASSERT_STR_EQ(tangine_value_as_string(reuse->get(reuse, "stored"), NULL), cases[i].want);
        tangine_spec_free(s[0]);
    }
    tangine_map_context_destroy(reuse);
    tangine_spec_free(flag);
    tangine_context *ctx = new_ctx();
    tangine_spec *key = in_str("key", "live");
    tangine_error *err = tangstd_session_get(ctx, &out, 1, NULL);
    ASSERT_NOT_NULL(err);
    tangine_error_free(err);
    tangine_spec *s[2] = {in_str("key", "obj"), out};
    err = tangstd_session_get(ctx, s, 2, NULL);
    ASSERT_STR_EQ(tangine_error_message(err), "json: cannot unmarshal object into Go value of type string");
    tangine_error_free(err);
    tangine_spec_free(s[0]);
    tangine_spec *ko[2] = {key, out};
    tangstd_session_init(&err_model);
    err = tangstd_session_get(ctx, ko, 2, NULL);
    ASSERT_STR_EQ(tangine_error_message(err), "session down");
    tangine_error_free(err);
    tangstd_session_init(NULL);
    err = tangstd_session_get(ctx, ko, 2, NULL);
    ASSERT_NOT_NULL(err);
    tangine_error_free(err);
    tangine_spec_free(key);
    tangine_spec_free(out);
    tangine_map_context_destroy(ctx);
    destroy(m);
}

/* TestSet */
static void test_set(void) {
    tangstd_session_model *m = tangstd_session_new_memory_session();
    tangstd_session_init(m);
    tangine_context *ctx = new_ctx();
    tangine_spec *key = in_str("key", "k"), *value = in_str("value", "v"), *ttl = in_int("ttl", 60);
    tangine_spec *all[3] = {key, value, ttl};
    tangine_error *err = tangstd_session_set(ctx, all, 3, NULL);
    ASSERT_NULL(err);
    tangine_error_free(err);
    bool found;
    char *got = mget_str(m, "k", &found, &err);
    ASSERT_STR_EQ(got, "v");
    free(got);
    tangine_error_free(err);
    tangine_spec *missing[3][2] = {{value, ttl}, {key, ttl}, {key, value}};
    for (int i = 0; i < 3; i++) {
        err = tangstd_session_set(ctx, missing[i], 2, NULL);
        ASSERT_NOT_NULL(err);
        tangine_error_free(err);
    }
    tangstd_session_init(NULL);
    err = tangstd_session_set(ctx, all, 3, NULL);
    ASSERT_NOT_NULL(err);
    tangine_error_free(err);
    tangine_spec_free(key);
    tangine_spec_free(value);
    tangine_spec_free(ttl);
    tangine_map_context_destroy(ctx);
    destroy(m);
}

/* TestMemorySessionDelete */
static void test_memory_session_delete(void) {
    tangstd_session_model *m = tangstd_session_new_memory_session();
    mset(m, "k", tangine_value_string("v"), MINUTE);
    tangine_error *err = m->del(m->self, NULL, "k");
    ASSERT_NULL(err);
    bool found = true;
    char *got = mget_str(m, "k", &found, &err);
    ASSERT_FALSE(found);
    free(got);
    tangine_error_free(err);
    err = m->del(m->self, NULL, "none");
    ASSERT_NULL(err);
    destroy(m);
}

/* TestMemorySessionGet */
static void test_memory_session_get(void) {
    tangstd_session_model *m = tangstd_session_new_memory_session();
    mset(m, "live", tangine_value_string("v"), MINUTE);
    mset(m, "blank", tangine_value_string(""), MINUTE);
    mset(m, "old", tangine_value_string("v"), -SECOND);
    bool found;
    tangine_error *err;
    char *got = mget_str(m, "live", &found, &err);
    ASSERT_TRUE(found && err == NULL);
    ASSERT_STR_EQ(got, "v");
    free(got);
    got = mget_str(m, "blank", &found, &err);
    ASSERT_TRUE(found && err == NULL);
    ASSERT_STR_EQ(got, "");
    free(got);
    /* 없거나 만료되면 found = false, dst(*out)는 건드리지 않는다 */
    tangine_value *keep = tangine_value_string("keep"), *dst = keep;
    err = m->get(m->self, NULL, "old", &found, &dst);
    ASSERT_TRUE(!found && err == NULL && dst == keep);
    err = m->get(m->self, NULL, "none", &found, &dst);
    ASSERT_TRUE(!found && err == NULL && dst == keep);
    tangine_value_release(keep);
    destroy(m);
}

/* TestMemorySessionSet */
static void test_memory_session_set(void) {
    tangstd_session_model *m = tangstd_session_new_memory_session();
    tangine_value *obj = tangine_value_map();
    tangine_value_map_set(obj, "a", tangine_value_int(1));
    tangine_error *err = m->set(m->self, NULL, "k", obj, MINUTE);
    ASSERT_NULL(err);
    tangine_value_release(obj);
    bool found;
    tangine_value *got = NULL, *a = NULL;
    err = m->get(m->self, NULL, "k", &found, &got);
    ASSERT_TRUE(found && err == NULL);
    ASSERT_TRUE(tangine_value_map_get(got, "a", &a) && tangine_value_kind_of(a) == TANGINE_VALUE_INT &&
                tangine_value_as_int(a) == 1);
    tangine_value_release(got);
    /* make(chan int) 대신 JSON으로 인코딩할 수 없는 PTR 값 */
    tangine_value *bad = tangine_value_ptr("chan int", NULL, NULL);
    err = m->set(m->self, NULL, "bad", bad, MINUTE);
    ASSERT_STR_EQ(tangine_error_message(err), "json: unsupported type: chan int");
    tangine_error_free(err);
    tangine_value_release(bad);
    destroy(m);
}

/* TestNewMemorySession */
static void test_new_memory_session(void) {
    tangstd_session_model *m = tangstd_session_new_memory_session();
    bool found = true;
    tangine_error *err;
    char *got = mget_str(m, "none", &found, &err);
    ASSERT_TRUE(!found && err == NULL && got == NULL);
    destroy(m);
}

/* TestMemorySession_Expiry */
static void test_memory_session_expiry(void) {
    tangstd_session_model *c = tangstd_session_new_memory_session();
    tangine_value *v = tangine_value_string("data");
    tangine_error *err = c->set(c->self, NULL, "k2", v, 1000000LL);
    tangine_value_release(v);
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
    tangstd_session_model *c = tangstd_session_new_memory_session();
    tangine_value *v = tangine_value_string("hello");
    tangine_error *err = c->set(c->self, NULL, "k1", v, 10 * SECOND);
    tangine_value_release(v);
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
    tangstd_session_model *c = tangstd_session_new_memory_session();
    mset(c, "k3", tangine_value_string("v1"), 10 * SECOND);
    mset(c, "k3", tangine_value_string("v2"), 10 * SECOND);
    bool found;
    tangine_error *err;
    char *got = mget_str(c, "k3", &found, &err);
    ASSERT_STR_EQ(got, "v2");
    free(got);
    tangine_error_free(err);
    destroy(c);
}

/* TestMemorySession_StructValue */
static void test_memory_session_struct_value(void) {
    tangstd_session_model *s = tangstd_session_new_memory_session();
    tangine_value *data = tangine_value_map();
    tangine_value_map_set(data, "user", tangine_value_string("alice"));
    tangine_value_map_set(data, "role", tangine_value_string("admin"));
    tangine_error *err = s->set(s->self, NULL, "k4", data, 10 * SECOND);
    tangine_value_release(data);
    ASSERT_NULL(err);
    bool found = false;
    tangine_value *val = NULL, *user = NULL, *role = NULL;
    err = s->get(s->self, NULL, "k4", &found, &val);
    ASSERT_NULL(err);
    ASSERT_TRUE(found);
    ASSERT_TRUE(tangine_value_map_get(val, "user", &user) && tangine_value_map_get(val, "role", &role));
    ASSERT_STR_EQ(tangine_value_as_string(user, NULL), "alice");
    ASSERT_STR_EQ(tangine_value_as_string(role, NULL), "admin");
    tangine_value_release(val);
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
