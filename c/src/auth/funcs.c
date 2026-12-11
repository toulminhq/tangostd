#define _POSIX_C_SOURCE 200809L
#include <tangostd/auth.h>

/* Funcs — auth 패키지의 TANGO 호출 함수 (비밀번호·리셋 토큰·JWT 발급/검증·refresh 회전·refresh 해시) */
static const toulmin_func_entry entries[] = {
    {"HashPassword", NULL, tangostd_auth_hash_password, "\n"
                                                         "in:\n"
                                                         "  password: string\n"
                                                         "out:\n"
                                                         "  hashed-password: string\n"},
    {"VerifyPassword", tangostd_auth_verify_password, NULL, "\n"
                                                             "in:\n"
                                                             "  password-hash: string\n"
                                                             "  password: string\n"},
    {"GenerateResetToken", NULL, tangostd_auth_generate_reset_token, "\n"
                                                                      "out:\n"
                                                                      "  token: string\n"
                                                                      "  hash: string\n"},
    {"NewOpaqueToken", NULL, tangostd_auth_new_opaque_token, "\n"
                                                              "out:\n"
                                                              "  token: string\n"
                                                              "  hash: string\n"},
    {"IssueToken", NULL, tangostd_auth_issue_token, "\n"
                                                     "in:\n"
                                                     "  claims: any\n"
                                                     "out:\n"
                                                     "  access-token: string\n"
                                                     "  expires-at: time.Time\n"},
    {"RefreshToken", NULL, tangostd_auth_refresh_token, "\n"
                                                         "in:\n"
                                                         "  claims: any\n"
                                                         "out:\n"
                                                         "  refresh-token: string\n"
                                                         "  expires-at: time.Time\n"
                                                         "  hash: string\n"},
    {"HashRefreshToken", NULL, tangostd_auth_hash_refresh_token, "\n"
                                                                  "in:\n"
                                                                  "  token: string\n"
                                                                  "out:\n"
                                                                  "  hash: string\n"},
    {"VerifyToken", NULL, tangostd_auth_verify_token, "\n"
                                                       "in:\n"
                                                       "  token: string\n"
                                                       "out:\n"
                                                       "  claims: map[string]any\n"},
    {"RefreshRotate", NULL, tangostd_auth_refresh_rotate, "\n"
                                                           "in:\n"
                                                           "  refresh-token: string\n"
                                                           "out:\n"
                                                           "  claims: map[string]any\n"
                                                           "  old-hash: string\n"
                                                           "  access-token: string\n"
                                                           "  refresh-token: string\n"
                                                           "  refresh-hash: string\n"
                                                           "  expires-at: time.Time\n"},
};

const toulmin_registry tangostd_auth_funcs = {entries, sizeof entries / sizeof entries[0]};
