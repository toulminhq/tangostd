#define _POSIX_C_SOURCE 200809L
#include <tangstd/errors.h>

#include "test.h"

static tangine_spec *in_int(const char *name, int64_t v) { return tangine_in_spec_value(name, tangine_value_int(v)); }
static tangine_spec *in_str(const char *name, const char *v) { return tangine_in_spec_value(name, tangine_value_string(v)); }

/* TestFuncs */
static void test_funcs(void) {
    tangine_error *e = tangine_registry_check(&tangstd_errors_funcs, "src/errors");
    if (e) fprintf(stderr, "%s\n", tangine_error_message(e));
    ASSERT_NULL(e);
    tangine_error_free(e);
}

/* TestResponse */
static void test_response(void) {
    tangine_context *ctx = tangine_map_context_create();
    tangine_map_context_set_value_destructor(ctx, tangine_value_release);
    tangine_spec *s[2] = {in_int("code", 403), in_str("message", "exam_close")};
    tangine_error *err = tangstd_errors_response(ctx, s, 2, NULL);
    tangstd_service_error *se = tangstd_errors_as_service_error(err);
    ASSERT_TRUE(se && se->status == 403);
    ASSERT_STR_EQ(se ? se->base.message : NULL, "exam_close");
    tangine_error_free(err);

    err = tangstd_errors_response(ctx, NULL, 0, NULL);
    ASSERT_NOT_NULL(err);
    ASSERT_NULL(tangstd_errors_as_service_error(err));
    tangine_error_free(err);

    tangine_spec *s2[1] = {in_int("code", 400)};
    err = tangstd_errors_response(ctx, s2, 1, NULL);
    ASSERT_TRUE(err && tangine_error_message(err)[0] != '\0');
    tangine_error_free(err);
    tangine_spec_free(s[0]);
    tangine_spec_free(s[1]);
    tangine_spec_free(s2[0]);
    tangine_map_context_destroy(ctx);
}

/* TestServiceErrorUnwrap */
static void test_unwrap(void) {
    tangine_error *root = tangine_errorf("root cause");
    tangstd_service_error *se = tangstd_errors_wrap(0, "", "", root);
    ASSERT_PTR_EQ(se->base.cause, root);
    tangine_error_free(&se->base);
    se = tangstd_errors_new(0, "", "");
    ASSERT_NULL(se->base.cause);
    tangine_error_free(&se->base);
}

/* TestNewPopulatesFields */
static void test_new_populates_fields(void) {
    tangstd_service_error *e = tangstd_errors_new(402, "credit_insufficient", "Insufficient credits");
    ASSERT_TRUE(e->status == 402);
    ASSERT_STR_EQ(e->code, "credit_insufficient");
    ASSERT_STR_EQ(e->base.message, "Insufficient credits");
    ASSERT_NULL(e->base.cause);
    ASSERT_NULL(e->details);
    ASSERT_STR_EQ(tangine_error_message(&e->base), "Insufficient credits");
    tangine_error_free(&e->base);
}

/* TestWithDetailsAttaches / TestWithDetailsNilSafe */
static void test_with_details(void) {
    tangstd_service_error *e = tangstd_errors_new(400, "bad_request", "Bad request");
    tangine_value *d = tangine_value_map();
    tangine_value *l = tangine_value_list();
    tangine_value_list_append(l, tangine_value_string("required"));
    tangine_value_map_set(d, "email", l);
    e = tangstd_errors_with_details(e, d);
    tangine_value *got = NULL;
    ASSERT_TRUE(tangine_value_map_get(e->details, "email", &got) && got != NULL);
    tangine_error_free(&e->base);

    tangine_value *x = tangine_value_map();
    tangine_value_map_set(x, "x", tangine_value_int(1));
    ASSERT_NULL(tangstd_errors_with_details(NULL, x));
}

/* TestWrapPreservesCause */
static void test_wrap_preserves_cause(void) {
    tangine_error *root = tangine_errorf("root cause");
    tangstd_service_error *e = tangstd_errors_wrap(500, "internal_error", "Internal error", root);
    ASSERT_TRUE(tangine_error_is(&e->base, root));
    tangine_error_free(&e->base);
}

void run_tests(void) {
    test_funcs();
    test_response();
    test_unwrap();
    test_new_populates_fields();
    test_with_details();
    test_wrap_preserves_cause();
}
