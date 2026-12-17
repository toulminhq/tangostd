#define _POSIX_C_SOURCE 200809L
#include <tangostd/session.h>

/* Funcs — session 패키지의 TANGO 호출 함수 (Set, Get, Delete) */
static const toulmin_func_entry entries[] = {
    {"Set", NULL, tangostd_session_set, "\n"
                                      "in:\n"
                                      "  key: string\n"
                                      "  value: string\n"
                                      "  ttl: int64\n"},
    {"Get", NULL, tangostd_session_get, "\n"
                                      "in:\n"
                                      "  key: string\n"
                                      "out:\n"
                                      "  found: bool\n"
                                      "  value: string\n"},
    {"Delete", NULL, tangostd_session_delete, "\n"
                                            "in:\n"
                                            "  key: string\n"},
};

const toulmin_registry tangostd_session_funcs = {entries, sizeof entries / sizeof entries[0]};
