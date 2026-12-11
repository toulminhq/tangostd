#define _POSIX_C_SOURCE 200809L
#include <tangostd/mfa.h>

/* Funcs — mfa 패키지의 TANGO 호출 함수 */
static const toulmin_func_entry entries[] = {
    {"NewTotpSecret", NULL, tangostd_mfa_new_totp_secret, "\n"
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
    {"CheckTotp", NULL, tangostd_mfa_check_totp, "\n"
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
    {"GenerateBackupCodes", NULL, tangostd_mfa_generate_backup_codes, "\n"
                                                                      "in:\n"
                                                                      "  user-id: int64\n"
                                                                      "  key-env: string\n"
                                                                      "  domain: string\n"
                                                                      "out:\n"
                                                                      "  codes: \"[]string\"\n"
                                                                      "  hashes: \"[]string\"\n"},
    {"HashBackupCode", NULL, tangostd_mfa_hash_backup_code, "\n"
                                                            "in:\n"
                                                            "  user-id: int64\n"
                                                            "  code: string\n"
                                                            "  key-env: string\n"
                                                            "  domain: string\n"
                                                            "out:\n"
                                                            "  hash: string\n"},
};

const toulmin_registry tangostd_mfa_funcs = {entries, sizeof entries / sizeof entries[0]};
