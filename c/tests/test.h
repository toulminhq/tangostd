#ifndef TANGOSTD_TEST_H
#define TANGOSTD_TEST_H

/* toulmin/c tests/test.h와 같은 꼴의 assert 매크로. 패키지마다 tests/<패키지>/ 가 run_tests()를 정의하고
   tests/runner.c의 main이 부른다. */

#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

extern int tangostd_test_checks;
extern int tangostd_test_failures;

#define TANGOSTD_CHECK(cond, msg) do {                                      \
        tangostd_test_checks++;                                            \
        if (!(cond)) {                                                     \
            tangostd_test_failures++;                                      \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, msg);  \
        }                                                                  \
    } while (0)

#define ASSERT_TRUE(cond)      TANGOSTD_CHECK((cond), #cond)
#define ASSERT_FALSE(cond)     TANGOSTD_CHECK(!(cond), "!(" #cond ")")
#define ASSERT_NULL(p)         TANGOSTD_CHECK((p) == NULL, #p " == NULL")
#define ASSERT_NOT_NULL(p)     TANGOSTD_CHECK((p) != NULL, #p " != NULL")
#define ASSERT_PTR_EQ(a, b)    TANGOSTD_CHECK((a) == (b), #a " == " #b)
static inline bool tangostd_test_str_eq(const char *a, const char *b) { return a && b && strcmp(a, b) == 0; }
#define ASSERT_STR_EQ(a, b)    TANGOSTD_CHECK(tangostd_test_str_eq((a), (b)), #a " == " #b)
#define ASSERT_NEAR(a, b, eps) TANGOSTD_CHECK(fabs((a) - (b)) < (eps), #a " ~= " #b)

/* 패키지 시험 진입점(tests/<패키지>/ 안의 .c 하나가 정의) */
void run_tests(void);

#endif /* TANGOSTD_TEST_H */
