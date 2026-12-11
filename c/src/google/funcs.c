#define _POSIX_C_SOURCE 200809L
#include <tangostd/google.h>

/* Funcs — google 패키지의 TANGO 호출 함수 (FetchTokeninfo, ValidateClaims) */
static const toulmin_func_entry entries[] = {
    {"FetchTokeninfo", NULL, tangostd_google_fetch_tokeninfo, "\n"
                                                              "in:\n"
                                                              "  id-token: string\n"
                                                              "  base-url-env: string\n"
                                                              "out:\n"
                                                              "  tokeninfo: map[string]any\n"},
    {"ValidateClaims", NULL, tangostd_google_validate_claims, "\n"
                                                              "in:\n"
                                                              "  tokeninfo: map[string]any\n"
                                                              "  client-id-env: string\n"
                                                              "out:\n"
                                                              "  google: map[string]any\n"},
};

const toulmin_registry tangostd_google_funcs = {entries, sizeof entries / sizeof entries[0]};
