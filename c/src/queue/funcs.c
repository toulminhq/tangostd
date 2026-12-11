#define _POSIX_C_SOURCE 200809L
#include <tangostd/queue.h>

/* Funcs — queue 패키지의 TANGO 호출 함수 (Publish) */
static const toulmin_func_entry entries[] = {
    {"Publish", NULL, tangostd_queue_publish, "\n"
                                              "in:\n"
                                              "  topic: string\n"
                                              "  payload: any\n"
                                              "  delay: int64\n"
                                              "  priority: string\n"},
};

const toulmin_registry tangostd_queue_funcs = {entries, sizeof entries / sizeof entries[0]};
