#define _POSIX_C_SOURCE 200809L
#include <tangostd/authz.h>
#include "test.h"
#include <stdlib.h>

static toulmin_context *ctx;
static toulmin_spec **original;
static int calls;
static double score;
static bool error_evidence;
static toulmin_status status;

static toulmin_status policy(toulmin_context *c, toulmin_spec *const *a, size_t n, void *ud, double *v, void **ev) {
    calls++;
    ASSERT_TRUE(c == ctx && a == original && n == 5 && !ud);
    toulmin_value *claim = NULL;
    ASSERT_TRUE(toulmin_specs_get(c, a, n, "claim", &claim));
    ASSERT_TRUE(toulmin_value_as_int(claim) == 42);
    toulmin_value_release(claim);
    *v = score;
    *ev = error_evidence ? toulmin_value_error(toulmin_errorf("policy error")) : NULL;
    return status;
}

static void check(toulmin_spec **a, size_t n, toulmin_func_entry *entry, int expected) {
    double v;
    void *ev = NULL;
    ASSERT_TRUE(!tangostd_authz_check(ctx, a, n, entry, &v, &ev));
    ASSERT_TRUE(v == expected);
    if (expected < 0) ASSERT_NOT_NULL(toulmin_value_as_error(ev));
    else ASSERT_NULL(ev);
    toulmin_value_release(ev);
}

void run_tests(void) {
    ASSERT_NULL(toulmin_registry_check(&tangostd_authz_funcs, "src/authz"));
    ctx = toulmin_map_context_create();
    toulmin_func_entry entry = {"Policy", policy, NULL, NULL};
    setenv("DISABLE_AUTHZ", "1", 1);
    check(NULL, 0, NULL, 1);
    check(NULL, 0, &entry, 1);
    unsetenv("DISABLE_AUTHZ");
    check(NULL, 0, NULL, -1);
    check(NULL, 0, &entry, -1);
    toulmin_value *owners = toulmin_value_map();
    toulmin_value_map_set(owners, "task", toulmin_value_map());
    toulmin_spec *a[] = {
        toulmin_in_spec_value("action", toulmin_value_string("read")),
        toulmin_in_spec_value("resource", toulmin_value_string("task")),
        toulmin_in_spec_value("resource-id", toulmin_value_string("one")),
        toulmin_in_spec_value("claim", toulmin_value_int(42)),
        toulmin_in_spec_value("owners", owners)
    };
    original = a;
    check(a, 5, NULL, -1);
    check(a, 1, &entry, -1);
    check(a, 5, (toulmin_func_entry *)tangostd_authz_funcs.entries, -1);
    ASSERT_TRUE(calls == 0);
    double scores[] = {-1, 0, 0.5, 1.01, NAN, 1};
    for (int i = 0; i < 6; i++) {
        score = scores[i];
        check(a, 5, &entry, i == 5 ? 1 : -1);
    }
    status = TOULMIN_ERR_RULE;
    check(a, 5, &entry, -1);
    status = TOULMIN_OK;
    error_evidence = true;
    check(a, 5, &entry, -1);
    toulmin_spec_free(a[4]);
    owners = toulmin_value_map();
    toulmin_value_map_set(owners, "invalid", toulmin_value_int(42));
    a[4] = toulmin_in_spec_value("owners", owners);
    check(a, 5, &entry, -1);
    ASSERT_TRUE(calls == 8);
    for (int i = 0; i < 5; i++) toulmin_spec_free(a[i]);
    toulmin_map_context_destroy(ctx);
}
