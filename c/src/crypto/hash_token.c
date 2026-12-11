#define _POSIX_C_SOURCE 200809L
#include <tangostd/crypto.h>

#include <stdlib.h>

#include <openssl/evp.h>

#include "../internal/internal.h"

toulmin_error *tangostd_crypto_hash_token(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    toulmin_value *tv;
    toulmin_error *err = toulmin_arg(ctx, specs, n_specs, "token", TOULMIN_VALUE_STRING, &tv);
    if (err) return err;
    size_t n;
    const char *token = toulmin_value_as_string(tv, &n);
    unsigned char sum[32];
    unsigned int sum_n = 0;
    int ok = EVP_Digest(token, n, sum, &sum_n, EVP_sha256(), NULL);
    toulmin_value_release(tv);
    if (ok != 1) return toulmin_errorf("crypto/sha256: digest failed");
    char *hex = tangostd__hex_encode(sum, sizeof sum);
    if (!hex) return toulmin_errorf("out of memory");
    toulmin_value *v = toulmin_value_string(hex);
    free(hex);
    return toulmin_specs_set(ctx, specs, n_specs, "hash", v);
}
