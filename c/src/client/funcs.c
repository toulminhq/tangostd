#define _POSIX_C_SOURCE 200809L
#include <tangstd/client.h>

/* Funcs — client 패키지의 TANGDOWN 호출 함수 (Describe) */
static const tangine_func_entry entries[] = {
    {"Describe", NULL, tangstd_client_describe, "\n"
                                                 "in:\n"
                                                 "  ip: string\n"
                                                 "  user-agent: string\n"
                                                 "out:\n"
                                                 "  info: map[string]any\n"},
};

const tangine_registry tangstd_client_funcs = {entries, sizeof entries / sizeof entries[0]};
