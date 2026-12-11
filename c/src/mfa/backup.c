#define _POSIX_C_SOURCE 200809L
#include "mfa_internal.h"

#include <inttypes.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/hmac.h>

#include "../internal/internal.h"

char *tangostd__mfa_normalize_backup_code(const char *code) {
    size_t a = 0, b = strlen(code);
    while (a < b && strchr(" \t\n\r\v\f", code[a])) a++;
    while (b > a && strchr(" \t\n\r\v\f", code[b - 1])) b--;
    char *out = malloc(b - a + 1);
    if (!out) return NULL;
    size_t o = 0;
    for (size_t i = a; i < b; i++) {
        char c = code[i];
        if (c == '-' || c == ' ' || c == '\t') continue;
        out[o++] = (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
    }
    out[o] = '\0';
    return out;
}

char *tangostd__mfa_backup_hash(const unsigned char *key, size_t key_n, int64_t user_id, const char *normalized) {
    char *msg = tangostd__sprintf("%" PRId64 ":%s", user_id, normalized);
    if (!msg) return NULL;
    unsigned char sum[EVP_MAX_MD_SIZE];
    unsigned int len = 0;
    bool ok = HMAC(EVP_sha256(), key, (int)key_n, (const unsigned char *)msg, strlen(msg), sum, &len) != NULL;
    free(msg);
    return ok ? tangostd__hex_encode(sum, len) : NULL;
}

toulmin_error *tangostd_mfa_generate_backup_codes(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                  void *user_data) {
    (void)user_data;
    int64_t user_id = 0;
    char *key_env = NULL, *domain = NULL;
    unsigned char key[TANGOSTD__MFA_KEY_LEN];
    toulmin_error *err = tangostd__arg_int(ctx, specs, n_specs, "user-id", &user_id);
    if (!err) err = tangostd__mfa_key_inputs(ctx, specs, n_specs, &key_env, &domain);
    if (!err) err = tangostd__mfa_sub_key(key_env, domain, "backup-code v1", key);
    free(key_env);
    free(domain);
    if (err) return err;
    char seen[TANGOSTD__MFA_BACKUP_CODE_COUNT][11];
    toulmin_value *codes = toulmin_value_list(), *hashes = toulmin_value_list();
    if (!codes || !hashes) err = toulmin_errorf("out of memory");
    for (size_t count = 0; !err && count < TANGOSTD__MFA_BACKUP_CODE_COUNT;) {
        unsigned char b[7];
        if (!tangostd__mfa_rand_hook(b, sizeof b)) {
            err = toulmin_errorf("mfa: random source failed");
            break;
        }
        char *enc = tangostd__mfa_b32_encode(b, sizeof b, TANGOSTD__MFA_B32_LOWER);
        if (!enc) {
            err = toulmin_errorf("out of memory");
            break;
        }
        char s[11];
        memcpy(s, enc, 10);
        s[10] = '\0';
        free(enc);
        bool dup = false;
        for (size_t i = 0; i < count && !dup; i++) dup = strcmp(seen[i], s) == 0;
        if (dup) continue;
        memcpy(seen[count++], s, sizeof s);
        char code[12];
        memcpy(code, s, 5);
        code[5] = '-';
        memcpy(code + 6, s + 5, 6);
        char *h = tangostd__mfa_backup_hash(key, sizeof key, user_id, s);
        if (!h || toulmin_value_list_append(codes, toulmin_value_string(code)) != TOULMIN_OK ||
            toulmin_value_list_append(hashes, toulmin_value_string(h)) != TOULMIN_OK)
            err = toulmin_errorf("out of memory");
        free(h);
    }
    OPENSSL_cleanse(key, sizeof key);
    OPENSSL_cleanse(seen, sizeof seen);
    if (!err) {
        err = toulmin_specs_set(ctx, specs, n_specs, "codes", codes);
        codes = NULL;
    }
    if (!err) {
        err = toulmin_specs_set(ctx, specs, n_specs, "hashes", hashes);
        hashes = NULL;
    }
    toulmin_value_release(codes);
    toulmin_value_release(hashes);
    return err;
}

toulmin_error *tangostd_mfa_hash_backup_code(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                             void *user_data) {
    (void)user_data;
    int64_t user_id = 0;
    char *code = NULL, *key_env = NULL, *domain = NULL;
    unsigned char key[TANGOSTD__MFA_KEY_LEN];
    toulmin_error *err = tangostd__arg_int(ctx, specs, n_specs, "user-id", &user_id);
    if (!err) err = tangostd__arg_string(ctx, specs, n_specs, "code", &code);
    if (!err) err = tangostd__mfa_key_inputs(ctx, specs, n_specs, &key_env, &domain);
    if (!err) err = tangostd__mfa_sub_key(key_env, domain, "backup-code v1", key);
    if (!err) {
        char *norm = tangostd__mfa_normalize_backup_code(code);
        char *h = norm ? tangostd__mfa_backup_hash(key, sizeof key, user_id, norm) : NULL;
        err = h ? toulmin_specs_set(ctx, specs, n_specs, "hash", toulmin_value_string(h)) : toulmin_errorf("out of memory");
        free(norm);
        free(h);
        OPENSSL_cleanse(key, sizeof key);
    }
    free(code);
    free(key_env);
    free(domain);
    return err;
}
