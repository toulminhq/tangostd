#define _POSIX_C_SOURCE 200809L
#include <tangstd/errors.h>

/* Funcs — errors 패키지의 TANGDOWN 호출 함수 (Response) */
static const tangine_func_entry entries[] = {
    {"Response", NULL, tangstd_errors_response, "\n"
                                                  "in:\n"
                                                  "  code: int64\n"
                                                  "  message: string\n"},
};

const tangine_registry tangstd_errors_funcs = {entries, sizeof entries / sizeof entries[0]};
