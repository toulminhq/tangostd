#define _POSIX_C_SOURCE 200809L
#include <tangostd/errors.h>

#include "test.h"

static toulmin_spec *in_int(const char *name, int64_t v) { return toulmin_in_spec_value(name, toulmin_value_int(v)); }
static toulmin_spec *in_str(const char *name, const char *v) { return toulmin_in_spec_value(name, toulmin_value_string(v)); }

/* TestFuncs */
static void test_funcs(void) {
    toulmin_error *e = toulmin_registry_check(&tangostd_errors_funcs, "src/errors");
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    toulmin_error_free(e);
}

/* TestResponse */
static void test_response(void) {
    toulmin_context *ctx = toulmin_map_context_create();
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    toulmin_spec *s[2] = {in_int("code", 403), in_str("message", "exam_close")};
    toulmin_error *err = tangostd_errors_response(ctx, s, 2, NULL);
    tangostd_service_error *se = tangostd_errors_as_service_error(err);
    ASSERT_TRUE(se && se->status == 403);
    ASSERT_STR_EQ(se ? se->base.message : NULL, "exam_close");
    toulmin_error_free(err);

    err = tangostd_errors_response(ctx, NULL, 0, NULL);
    ASSERT_NOT_NULL(err);
    ASSERT_NULL(tangostd_errors_as_service_error(err));
    toulmin_error_free(err);

    toulmin_spec *s2[1] = {in_int("code", 400)};
    err = tangostd_errors_response(ctx, s2, 1, NULL);
    ASSERT_TRUE(err && toulmin_error_message(err)[0] != '\0');
    toulmin_error_free(err);
    toulmin_spec_free(s[0]);
    toulmin_spec_free(s[1]);
    toulmin_spec_free(s2[0]);
    toulmin_map_context_destroy(ctx);
}

/* TestServiceErrorUnwrap */
static void test_unwrap(void) {
    toulmin_error *root = toulmin_errorf("root cause");
    tangostd_service_error *se = tangostd_errors_wrap(0, "", "", root);
    ASSERT_PTR_EQ(se->base.cause, root);
    toulmin_error_free(&se->base);
    se = tangostd_errors_new(0, "", "");
    ASSERT_NULL(se->base.cause);
    toulmin_error_free(&se->base);
}

/* TestNewPopulatesFields */
static void test_new_populates_fields(void) {
    tangostd_service_error *e = tangostd_errors_new(402, "credit_insufficient", "Insufficient credits");
    ASSERT_TRUE(e->status == 402);
    ASSERT_STR_EQ(e->code, "credit_insufficient");
    ASSERT_STR_EQ(e->base.message, "Insufficient credits");
    ASSERT_NULL(e->base.cause);
    ASSERT_NULL(e->details);
    ASSERT_STR_EQ(toulmin_error_message(&e->base), "Insufficient credits");
    toulmin_error_free(&e->base);
}

/* TestWithDetailsAttaches / TestWithDetailsNilSafe */
static void test_with_details(void) {
    tangostd_service_error *e = tangostd_errors_new(400, "bad_request", "Bad request");
    toulmin_value *d = toulmin_value_map();
    toulmin_value *l = toulmin_value_list();
    toulmin_value_list_append(l, toulmin_value_string("required"));
    toulmin_value_map_set(d, "email", l);
    e = tangostd_errors_with_details(e, d);
    toulmin_value *got = NULL;
    ASSERT_TRUE(toulmin_value_map_get(e->details, "email", &got) && got != NULL);
    toulmin_error_free(&e->base);

    toulmin_value *x = toulmin_value_map();
    toulmin_value_map_set(x, "x", toulmin_value_int(1));
    ASSERT_NULL(tangostd_errors_with_details(NULL, x));
}

/* TestWrapPreservesCause */
static void test_wrap_preserves_cause(void) {
    toulmin_error *root = toulmin_errorf("root cause");
    tangostd_service_error *e = tangostd_errors_wrap(500, "internal_error", "Internal error", root);
    ASSERT_TRUE(toulmin_error_is(&e->base, root));
    toulmin_error_free(&e->base);
}

void run_tests(void) {
    test_funcs();
    test_response();
    test_unwrap();
    test_new_populates_fields();
    test_with_details();
    test_wrap_preserves_cause();
}
