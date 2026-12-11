#define _POSIX_C_SOURCE 200809L
#include <tangostd/pagination.h>

#include "test.h"

/* TestFuncs */
static void test_funcs(void) {
    toulmin_error *e = toulmin_registry_check(&tangostd_pagination_funcs, "src/pagination");
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    toulmin_error_free(e);
}

void run_tests(void) { test_funcs(); }
