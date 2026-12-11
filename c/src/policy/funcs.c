#define _POSIX_C_SOURCE 200809L
#include <tangostd/policy.h>

/* Funcs — policy 패키지의 TANGO 호출 함수. 기준 입력 header·role·list는 형 있는 Spec
   HeaderSpec·RoleSpec·IPListSpec으로도 받는다. IsOwner·IsInRole이 비교하는 ID·역할은 any
   (문자열·json.Number·정수·실수, 값으로 같다: int64 5 = "5" = json.Number "5"). */
static const toulmin_func_entry entries[] = {
    {"HasHeader", tangostd_policy_has_header, NULL, "\n"
                                                    "in:\n"
                                                    "  header: string\n"
                                                    "  headers: map[string]string\n"},
    {"IsAuthenticated", tangostd_policy_is_authenticated, NULL, "\n"
                                                                "in:\n"
                                                                "  user: any\n"},
    {"IsIPInList", tangostd_policy_is_ip_in_list, NULL, "\n"
                                                        "in:\n"
                                                        "  list: \"[]string\"\n"
                                                        "  client-ip: string\n"},
    {"IsInRole", tangostd_policy_is_in_role, NULL, "\n"
                                                   "in:\n"
                                                   "  user: any\n"
                                                   "  user-role: any\n"
                                                   "  role: any\n"},
    {"IsOwner", tangostd_policy_is_owner, NULL, "\n"
                                                "in:\n"
                                                "  user: any\n"
                                                "  user-id: any\n"
                                                "  resource-owner: any\n"},
    {"IsRateLimited", tangostd_policy_is_rate_limited, NULL, "\n"
                                                             "in:\n"
                                                             "  rate-limiter: RateLimiter\n"
                                                             "  client-ip: string\n"},
};

const toulmin_registry tangostd_policy_funcs = {entries, sizeof entries / sizeof entries[0]};
