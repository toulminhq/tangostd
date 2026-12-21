#ifndef TANGSTD_TEST_H
#define TANGSTD_TEST_H

/* tangine/c tests/test.h와 같은 꼴의 assert 매크로. 패키지마다 tests/<패키지>/ 가 run_tests()를 정의하고
   tests/runner.c의 main이 부른다. */

#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

extern int tangstd_test_checks;
extern int tangstd_test_failures;

#define TANGSTD_CHECK(cond, msg) do {                                      \
        tangstd_test_checks++;                                            \
        if (!(cond)) {                                                     \
            tangstd_test_failures++;                                      \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, msg);  \
        }                                                                  \
    } while (0)

#define ASSERT_TRUE(cond)      TANGSTD_CHECK((cond), #cond)
#define ASSERT_FALSE(cond)     TANGSTD_CHECK(!(cond), "!(" #cond ")")
#define ASSERT_NULL(p)         TANGSTD_CHECK((p) == NULL, #p " == NULL")
#define ASSERT_NOT_NULL(p)     TANGSTD_CHECK((p) != NULL, #p " != NULL")
#define ASSERT_PTR_EQ(a, b)    TANGSTD_CHECK((a) == (b), #a " == " #b)
static inline bool tangstd_test_str_eq(const char *a, const char *b) { return a && b && strcmp(a, b) == 0; }
#define ASSERT_STR_EQ(a, b)    TANGSTD_CHECK(tangstd_test_str_eq((a), (b)), #a " == " #b)
#define ASSERT_NEAR(a, b, eps) TANGSTD_CHECK(fabs((a) - (b)) < (eps), #a " ~= " #b)

/* 패키지 시험 진입점(tests/<패키지>/ 안의 .c 하나가 정의) */
void run_tests(void);

#endif /* TANGSTD_TEST_H */
