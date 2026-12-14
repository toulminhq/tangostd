#define _POSIX_C_SOURCE 200809L
#include <tangostd/expression.h>

/* Funcs — expression 패키지의 TANGO 호출 함수 (Go funcs.go와 같은 이름·Usage) */
static const toulmin_func_entry entries[] = {
    {"Each", NULL, tangostd_expression_each, "\nin:\n  items: any\n  do: any\n"},
    {"MatchesPattern", tangostd_expression_matches_pattern, NULL, "\nin:\n  value: string\n  pattern: string\n"},
    {"CountExceeds", tangostd_expression_count_exceeds, NULL, "\nin:\n  value: any\n  max: int64\n"},
    {"HasDuplicates", tangostd_expression_has_duplicates, NULL, "\nin:\n  list: any\n"},
    {"HasKey", tangostd_expression_has_key, NULL, "\nin:\n  value: any\n  key: string\n"},
    {"IsEmpty", tangostd_expression_is_empty, NULL, "\n"
     "in:\n"
     "  value: any\n"},
    {"IsNotEmpty", tangostd_expression_is_not_empty, NULL, "\n"
     "in:\n"
     "  value: any\n"},
    {"Equals", tangostd_expression_equals, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"NotEquals", tangostd_expression_not_equals, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"EqualsIgnoreCase", tangostd_expression_equals_ignore_case, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"NotEqualsIgnoreCase", tangostd_expression_not_equals_ignore_case, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"IsIn", tangostd_expression_is_in, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  list: any\n"},
    {"IsNotIn", tangostd_expression_is_not_in, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  list: any\n"},
    {"IsGreaterThan", tangostd_expression_is_greater_than, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"IsNotGreaterThan", tangostd_expression_is_not_greater_than, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"IsLessThan", tangostd_expression_is_less_than, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"IsNotLessThan", tangostd_expression_is_not_less_than, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"IsAtLeast", tangostd_expression_is_at_least, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"IsNotAtLeast", tangostd_expression_is_not_at_least, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"IsAtMost", tangostd_expression_is_at_most, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"IsNotAtMost", tangostd_expression_is_not_at_most, NULL, "\n"
     "in:\n"
     "  value: any\n"
     "  target: any\n"},
    {"IsTrue", tangostd_expression_is_true, NULL, "\n"
     "in:\n"
     "  value: any\n"},
    {"IsNotTrue", tangostd_expression_is_not_true, NULL, "\n"
     "in:\n"
     "  value: any\n"},
};

const toulmin_registry tangostd_expression_funcs = {entries, sizeof entries / sizeof entries[0]};
