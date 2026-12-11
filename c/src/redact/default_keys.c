#define _POSIX_C_SOURCE 200809L
#include <tangostd/redact.h>

/* DefaultKeys (Go 맵 선언 순서) */
const char *const tangostd_redact_default_keys[] = {
    "password",      "password_hash", "passwordhash",  "secret",        "token",         "access_token",
    "refresh_token", "api_key",       "apikey",        "ssn",           "credit_card",   "cvv",
    "authorization", "password-hash", "access-token",  "refresh-token", "api-key",       "credit-card",
    "id_token",      "id-token",      "client_secret", "client-secret", "private_key",   "private-key",
    "secret_enc",    "secret-enc",    "cookie",        "set-cookie",
};

const size_t tangostd_redact_default_keys_n = sizeof tangostd_redact_default_keys / sizeof tangostd_redact_default_keys[0];
