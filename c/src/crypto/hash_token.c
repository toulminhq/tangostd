#define _POSIX_C_SOURCE 200809L
#include <tangstd/crypto.h>

#include <stdlib.h>

#include <openssl/evp.h>

#include "../internal/internal.h"

tangine_error *tangstd_crypto_hash_token(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    tangine_value *tv;
    tangine_error *err = tangine_arg(ctx, specs, n_specs, "token", TANGINE_VALUE_STRING, &tv);
    if (err) return err;
    size_t n;
    const char *token = tangine_value_as_string(tv, &n);
    unsigned char sum[32];
    unsigned int sum_n = 0;
    int ok = EVP_Digest(token, n, sum, &sum_n, EVP_sha256(), NULL);
    tangine_value_release(tv);
    if (ok != 1) return tangine_errorf("crypto/sha256: digest failed");
    char *hex = tangstd__hex_encode(sum, sizeof sum);
    if (!hex) return tangine_errorf("out of memory");
    tangine_value *v = tangine_value_string(hex);
    free(hex);
    return tangine_specs_set(ctx, specs, n_specs, "hash", v);
}
