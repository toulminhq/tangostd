#define _POSIX_C_SOURCE 200809L
#include <tangstd/session.h>

/* Funcs — session 패키지의 TANGDOWN 호출 함수 (Set, Get, Delete) */
static const tangine_func_entry entries[] = {
    {"Set", NULL, tangstd_session_set, "\n"
                                      "in:\n"
                                      "  key: string\n"
                                      "  value: string\n"
                                      "  ttl: int64\n"},
    {"Get", NULL, tangstd_session_get, "\n"
                                      "in:\n"
                                      "  key: string\n"
                                      "out:\n"
                                      "  found: bool\n"
                                      "  value: string\n"},
    {"Delete", NULL, tangstd_session_delete, "\n"
                                            "in:\n"
                                            "  key: string\n"},
};

const tangine_registry tangstd_session_funcs = {entries, sizeof entries / sizeof entries[0]};
