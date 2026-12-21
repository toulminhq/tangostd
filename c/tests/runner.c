#include "test.h"

int tangstd_test_checks = 0;
int tangstd_test_failures = 0;

int main(void) {
    run_tests();
    printf("%d checks, %d failures\n", tangstd_test_checks, tangstd_test_failures);
    return tangstd_test_failures == 0 ? 0 : 1;
}
