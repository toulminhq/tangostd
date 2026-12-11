#include "test.h"

int tangostd_test_checks = 0;
int tangostd_test_failures = 0;

int main(void) {
    run_tests();
    printf("%d checks, %d failures\n", tangostd_test_checks, tangostd_test_failures);
    return tangostd_test_failures == 0 ? 0 : 1;
}
