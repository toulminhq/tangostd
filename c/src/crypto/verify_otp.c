#define _POSIX_C_SOURCE 200809L
#include <tangstd/crypto.h>

#include <stdlib.h>
#include <string.h>

#include <openssl/crypto.h>

#include "../internal/internal.h"
#include "crypto_internal.h"

/* totp.Validate(passcode, secret): 지금(UTC) 기준 counter, counter+1, counter-1 순서로 hotp.ValidateCustom.
   passcode는 TrimSpace 뒤 6자여야 하고, secret을 base32로 풀지 못하면 false다. */
static bool totp_validate(const char *passcode, const char *secret) {
    const char *p = passcode;
    size_t n = strlen(p);
    while (n && (*p == ' ' || (*p >= '\t' && *p <= '\r'))) { p++; n--; }
    while (n && (p[n - 1] == ' ' || (p[n - 1] >= '\t' && p[n - 1] <= '\r'))) n--;
    if (n != 6) return false;
    int64_t now = tangstd__now();
    int64_t sec = now / 1000000000;
    if (now % 1000000000 != 0 && now < 0) sec--;
    const int64_t steps[3] = {0, 30, -30};
    for (int i = 0; i < 3; i++) {
        char code[7];
        if (!tangstd__crypto_totp_code(secret, sec + steps[i], code)) return false;
        if (CRYPTO_memcmp(code, p, 6) == 0) return true;
    }
    return false;
}

tangine_status tangstd_crypto_verify_otp(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                          void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    *out_verdict = -1;
    *out_evidence = NULL;
    char *code;
    tangine_error *err = tangstd__arg_string(ctx, specs, n_specs, "code", &code);
    if (err) { *out_evidence = tangine_value_error(err); return TANGINE_OK; }
    char *secret;
    err = tangstd__arg_string(ctx, specs, n_specs, "secret", &secret);
    if (err) { free(code); *out_evidence = tangine_value_error(err); return TANGINE_OK; }
    bool ok = totp_validate(code, secret);
    free(code);
    free(secret);
    if (!ok) { *out_evidence = tangine_value_error(tangine_errorf("invalid OTP code")); return TANGINE_OK; }
    *out_verdict = 1;
    return TANGINE_OK;
}
