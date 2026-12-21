#define _POSIX_C_SOURCE 200809L
#include <tangstd/authz.h>
#include "test.h"
#include <stdlib.h>

static tangine_context *ctx;
static tangine_spec **original;
static int calls;
static double score;
static bool error_evidence;
static tangine_status status;

static tangine_status policy(tangine_context *c, tangine_spec *const *a, size_t n, void *ud, double *v, void **ev) {
    calls++;
    ASSERT_TRUE(c == ctx && a == original && n == 5 && !ud);
    tangine_value *claim = NULL;
    ASSERT_TRUE(tangine_specs_get(c, a, n, "claim", &claim));
    ASSERT_TRUE(tangine_value_as_int(claim) == 42);
    tangine_value_release(claim);
    *v = score;
    *ev = error_evidence ? tangine_value_error(tangine_errorf("policy error")) : NULL;
    return status;
}

static void check(tangine_spec **a, size_t n, tangine_func_entry *entry, int expected) {
    double v;
    void *ev = NULL;
    ASSERT_TRUE(!tangstd_authz_check(ctx, a, n, entry, &v, &ev));
    ASSERT_TRUE(v == expected);
    if (expected < 0) ASSERT_NOT_NULL(tangine_value_as_error(ev));
    else ASSERT_NULL(ev);
    tangine_value_release(ev);
}

void run_tests(void) {
    ASSERT_NULL(tangine_registry_check(&tangstd_authz_funcs, "src/authz"));
    ctx = tangine_map_context_create();
    tangine_func_entry entry = {"Policy", policy, NULL, NULL};
    setenv("DISABLE_AUTHZ", "1", 1);
    check(NULL, 0, NULL, 1);
    check(NULL, 0, &entry, 1);
    unsetenv("DISABLE_AUTHZ");
    check(NULL, 0, NULL, -1);
    check(NULL, 0, &entry, -1);
    tangine_value *owners = tangine_value_map();
    tangine_value_map_set(owners, "task", tangine_value_map());
    tangine_spec *a[] = {
        tangine_in_spec_value("action", tangine_value_string("read")),
        tangine_in_spec_value("resource", tangine_value_string("task")),
        tangine_in_spec_value("resource-id", tangine_value_string("one")),
        tangine_in_spec_value("claim", tangine_value_int(42)),
        tangine_in_spec_value("owners", owners)
    };
    original = a;
    check(a, 5, NULL, -1);
    check(a, 1, &entry, -1);
    check(a, 5, (tangine_func_entry *)tangstd_authz_funcs.entries, -1);
    ASSERT_TRUE(calls == 0);
    double scores[] = {-1, 0, 0.5, 1.01, NAN, 1};
    for (int i = 0; i < 6; i++) {
        score = scores[i];
        check(a, 5, &entry, i == 5 ? 1 : -1);
    }
    status = TANGINE_ERR_RULE;
    check(a, 5, &entry, -1);
    status = TANGINE_OK;
    error_evidence = true;
    check(a, 5, &entry, -1);
    tangine_spec_free(a[4]);
    owners = tangine_value_map();
    tangine_value_map_set(owners, "invalid", tangine_value_int(42));
    a[4] = tangine_in_spec_value("owners", owners);
    check(a, 5, &entry, -1);
    ASSERT_TRUE(calls == 8);
    for (int i = 0; i < 5; i++) tangine_spec_free(a[i]);
    tangine_map_context_destroy(ctx);
}
