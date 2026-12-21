#define _POSIX_C_SOURCE 200809L
#include <tangstd/expression.h>

/* Funcs — expression 패키지의 TANGDOWN 호출 함수 (Go funcs.go와 같은 이름·Usage) */
static const tangine_func_entry entries[] = {
    {"Each", NULL, tangstd_expression_each, "\nin:\n  items: any\n  do: any\n"},
    {"MatchesPattern", tangstd_expression_matches_pattern, NULL, "\nin:\n  value: string\n  pattern: string\n"},
    {"CountExceeds", tangstd_expression_count_exceeds, NULL, "\nin:\n  value: any\n  max: int64\n"},
    {"HasDuplicates", tangstd_expression_has_duplicates, NULL, "\nin:\n  list: any\n"},
    {"HasKey", tangstd_expression_has_key, NULL, "\nin:\n  value: any\n  key: string\n"},
    {"IsEmpty", tangstd_expression_is_empty, NULL, "\n"
     "in:\n"
     "  value: any\n"},
    {"IsNotEmpty", tangstd_expression_is_not_empty, NULL, "\n"
     "in:\n"
     "  value: any\n"},
    {"Equals", tangstd_expression_equals, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"NotEquals", tangstd_expression_not_equals, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"EqualsIgnoreCase", tangstd_expression_equals_ignore_case, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"NotEqualsIgnoreCase", tangstd_expression_not_equals_ignore_case, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"IsIn", tangstd_expression_is_in, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  list: any\n"},
    {"IsNotIn", tangstd_expression_is_not_in, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  list: any\n"},
    {"IsGreaterThan", tangstd_expression_is_greater_than, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"IsNotGreaterThan", tangstd_expression_is_not_greater_than, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"IsLessThan", tangstd_expression_is_less_than, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"IsNotLessThan", tangstd_expression_is_not_less_than, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"IsAtLeast", tangstd_expression_is_at_least, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"IsNotAtLeast", tangstd_expression_is_not_at_least, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"IsAtMost", tangstd_expression_is_at_most, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"IsNotAtMost", tangstd_expression_is_not_at_most, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"IsTrue", tangstd_expression_is_true, NULL, "\n"
     "in:\n"
     "  value: any\n"},
    {"IsNotTrue", tangstd_expression_is_not_true, NULL, "\n"
     "in:\n"
     "  value: any\n"},
};

const tangine_registry tangstd_expression_funcs = {entries, sizeof entries / sizeof entries[0]};
