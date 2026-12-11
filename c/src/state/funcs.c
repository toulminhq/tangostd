#define _POSIX_C_SOURCE 200809L
#include <tangostd/state.h>

/* Funcs — state 패키지의 TANGO 호출 함수 (rules). 등록 이름·Usage는 Go funcs.go와 같다(이름 순). */
static const toulmin_func_entry entries[] = {
    {"IsCurrentState", tangostd_state_is_current_state, NULL, "\n"
                                                              "in:\n"
                                                              "  from: any\n"
                                                              "  current-state: any\n"},
    {"IsExpired", tangostd_state_is_expired, NULL, "\n"
                                                   "in:\n"
                                                   "  expires-at: time.Time\n"},
    {"IsOwner", tangostd_state_is_owner, NULL, "\n"
                                               "in:\n"
                                               "  user-id: any\n"
                                               "  resource-owner-id: any\n"},
};

const toulmin_registry tangostd_state_funcs = {entries, sizeof entries / sizeof entries[0]};
