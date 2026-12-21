#define _POSIX_C_SOURCE 200809L
#include <tangstd/cache.h>

/* Funcs — cache 패키지의 TANGDOWN 호출 함수 (Set, Get, Delete) */
static const tangine_func_entry entries[] = {
    {"Set", NULL, tangstd_cache_set, "\n"
                                      "in:\n"
                                      "  key: string\n"
                                      "  value: string\n"
                                      "  ttl: int64\n"},
    {"Get", NULL, tangstd_cache_get, "\n"
                                      "in:\n"
                                      "  key: string\n"
                                      "out:\n"
                                      "  value: string\n"},
    {"Delete", NULL, tangstd_cache_delete, "\n"
                                            "in:\n"
                                            "  key: string\n"},
};

const tangine_registry tangstd_cache_funcs = {entries, sizeof entries / sizeof entries[0]};
