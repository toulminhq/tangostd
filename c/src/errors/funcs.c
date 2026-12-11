#define _POSIX_C_SOURCE 200809L
#include <tangostd/errors.h>

/* Funcs — errors 패키지의 TANGO 호출 함수 (Response) */
static const toulmin_func_entry entries[] = {
    {"Response", NULL, tangostd_errors_response, "\n"
                                                  "in:\n"
                                                  "  code: int64\n"
                                                  "  message: string\n"},
};

const toulmin_registry tangostd_errors_funcs = {entries, sizeof entries / sizeof entries[0]};
