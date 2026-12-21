#define _POSIX_C_SOURCE 200809L
#include <tangstd/pagination.h>

#include "test.h"

/* TestFuncs */
static void test_funcs(void) {
    tangine_error *e = tangine_registry_check(&tangstd_pagination_funcs, "src/pagination");
    if (e) fprintf(stderr, "%s\n", tangine_error_message(e));
    ASSERT_NULL(e);
    tangine_error_free(e);
}

void run_tests(void) { test_funcs(); }
