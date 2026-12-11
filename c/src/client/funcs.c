#define _POSIX_C_SOURCE 200809L
#include <tangostd/client.h>

/* Funcs — client 패키지의 TANGO 호출 함수 (Describe) */
static const toulmin_func_entry entries[] = {
    {"Describe", NULL, tangostd_client_describe, "\n"
                                                 "in:\n"
                                                 "  ip: string\n"
                                                 "  user-agent: string\n"
                                                 "out:\n"
                                                 "  info: map[string]any\n"},
};

const toulmin_registry tangostd_client_funcs = {entries, sizeof entries / sizeof entries[0]};
