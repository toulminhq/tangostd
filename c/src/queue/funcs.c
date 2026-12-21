#define _POSIX_C_SOURCE 200809L
#include <tangstd/queue.h>

/* Funcs — queue 패키지의 TANGDOWN 호출 함수 (Publish) */
static const tangine_func_entry entries[] = {
    {"Publish", NULL, tangstd_queue_publish, "\n"
                                              "in:\n"
                                              "  topic: string\n"
                                              "  payload: any\n"
                                              "  delay: int64\n"
                                              "  priority: string\n"},
};

const tangine_registry tangstd_queue_funcs = {entries, sizeof entries / sizeof entries[0]};
