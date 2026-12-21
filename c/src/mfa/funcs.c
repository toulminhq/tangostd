#define _POSIX_C_SOURCE 200809L
#include <tangstd/mfa.h>

/* Funcs — mfa 패키지의 TANGDOWN 호출 함수 */
static const tangine_func_entry entries[] = {
    {"NewTotpSecret", NULL, tangstd_mfa_new_totp_secret, "\n"
                                                          "in:\n"
                                                          "  user-id: int64\n"
                                                          "  account-name: string\n"
                                                          "  issuer: string\n"
                                                          "  key-env: string\n"
                                                          "  domain: string\n"
                                                          "out:\n"
                                                          "  secret: string\n"
                                                          "  secret-enc: string\n"
                                                          "  otpauth-uri: string\n"},
    {"CheckTotp", NULL, tangstd_mfa_check_totp, "\n"
                                                 "in:\n"
                                                 "  user-id: int64\n"
                                                 "  secret-enc: string\n"
                                                 "  code: string\n"
                                                 "  last-used-step: int64\n"
                                                 "  key-env: string\n"
                                                 "  domain: string\n"
                                                 "out:\n"
                                                 "  failed: bool\n"
                                                 "  step: int64\n"},
    {"GenerateBackupCodes", NULL, tangstd_mfa_generate_backup_codes, "\n"
                                                                      "in:\n"
                                                                      "  user-id: int64\n"
                                                                      "  key-env: string\n"
                                                                      "  domain: string\n"
                                                                      "out:\n"
                                                                      "  codes: \"[]string\"\n"
                                                                      "  hashes: \"[]string\"\n"},
    {"HashBackupCode", NULL, tangstd_mfa_hash_backup_code, "\n"
                                                            "in:\n"
                                                            "  user-id: int64\n"
                                                            "  code: string\n"
                                                            "  key-env: string\n"
                                                            "  domain: string\n"
                                                            "out:\n"
                                                            "  hash: string\n"},
};

const tangine_registry tangstd_mfa_funcs = {entries, sizeof entries / sizeof entries[0]};
