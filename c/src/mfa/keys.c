#define _POSIX_C_SOURCE 200809L
#include "mfa_internal.h"

#include <inttypes.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/rand.h>

#include "../internal/internal.h"

#define NONCE_LEN 12
#define TAG_LEN 16

static int default_rand(unsigned char *buf, size_t n) {
    if (n > INT32_MAX) return 0;
    return RAND_bytes(buf, (int)n) == 1;
}

int (*tangstd__mfa_rand_hook)(unsigned char *buf, size_t n) = default_rand;

tangine_error *tangstd__mfa_key_inputs(tangine_context *ctx, tangine_spec *const *specs, size_t n,
                                        char **key_env, char **domain) {
    *key_env = NULL;
    *domain = NULL;
    tangine_error *err = tangstd__arg_string(ctx, specs, n, "key-env", key_env);
    if (err) return err;
    err = tangstd__arg_string(ctx, specs, n, "domain", domain);
    if (err) {
        free(*key_env);
        *key_env = NULL;
    }
    return err;
}

static bool is_space(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f'; }

static int hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

tangine_error *tangstd__mfa_master_key(const char *key_env, unsigned char out[TANGSTD__MFA_KEY_LEN]) {
    const char *v = getenv(key_env);
    if (!v) v = "";
    size_t a = 0, b = strlen(v);
    while (a < b && is_space(v[a])) a++;
    while (b > a && is_space(v[b - 1])) b--;
    bool ok = b - a == 2 * TANGSTD__MFA_KEY_LEN;
    for (size_t i = 0; ok && i < TANGSTD__MFA_KEY_LEN; i++) {
        int hi = hex_val(v[a + 2 * i]), lo = hex_val(v[a + 2 * i + 1]);
        if (hi < 0 || lo < 0) ok = false;
        else out[i] = (unsigned char)(hi << 4 | lo);
    }
    if (!ok) {
        memset(out, 0, TANGSTD__MFA_KEY_LEN);
        return tangine_errorf("mfa: %s must be 64 hex characters (32 bytes)", key_env);
    }
    return NULL;
}

tangine_error *tangstd__mfa_sub_key(const char *key_env, const char *domain, const char *purpose,
                                     unsigned char out[TANGSTD__MFA_KEY_LEN]) {
    unsigned char master[TANGSTD__MFA_KEY_LEN];
    tangine_error *err = tangstd__mfa_master_key(key_env, master);
    if (err) return err;
    char *msg = tangstd__sprintf("%s mfa %s", domain, purpose);
    unsigned int len = 0;
    bool ok = msg && HMAC(EVP_sha256(), master, sizeof master, (const unsigned char *)msg, strlen(msg), out, &len) &&
              len == TANGSTD__MFA_KEY_LEN;
    free(msg);
    OPENSSL_cleanse(master, sizeof master);
    return ok ? NULL : tangine_errorf("mfa: key derivation failed");
}

char *tangstd__mfa_secret_aad(const char *domain, int64_t user_id) {
    return tangstd__sprintf("%s-totp-secret:%" PRId64, domain, user_id);
}

/* AES-256-GCM. enc=true면 in → out(같은 길이) + tag, 아니면 tag로 검증. 성공 true. */
static bool gcm(bool enc, const unsigned char key[TANGSTD__MFA_KEY_LEN], const unsigned char nonce[NONCE_LEN],
                const char *aad, const unsigned char *in, size_t n, unsigned char *out, unsigned char tag[TAG_LEN]) {
    if (n > INT32_MAX) return false;
    EVP_CIPHER_CTX *c = EVP_CIPHER_CTX_new();
    if (!c) return false;
    int len = 0;
    bool ok = (enc ? EVP_EncryptInit_ex(c, EVP_aes_256_gcm(), NULL, key, nonce)
                   : EVP_DecryptInit_ex(c, EVP_aes_256_gcm(), NULL, key, nonce)) == 1;
    ok = ok && (enc ? EVP_EncryptUpdate(c, NULL, &len, (const unsigned char *)aad, (int)strlen(aad))
                    : EVP_DecryptUpdate(c, NULL, &len, (const unsigned char *)aad, (int)strlen(aad))) == 1;
    if (ok && n > 0)
        ok = (enc ? EVP_EncryptUpdate(c, out, &len, in, (int)n) : EVP_DecryptUpdate(c, out, &len, in, (int)n)) == 1;
    if (enc) {
        ok = ok && EVP_EncryptFinal_ex(c, out + n, &len) == 1;
        ok = ok && EVP_CIPHER_CTX_ctrl(c, EVP_CTRL_GCM_GET_TAG, TAG_LEN, tag) == 1;
    } else {
        ok = ok && EVP_CIPHER_CTX_ctrl(c, EVP_CTRL_GCM_SET_TAG, TAG_LEN, tag) == 1;
        ok = ok && EVP_DecryptFinal_ex(c, out + n, &len) == 1;
    }
    EVP_CIPHER_CTX_free(c);
    return ok;
}

tangine_error *tangstd__mfa_encrypt_secret(const char *key_env, const char *domain, int64_t user_id,
                                            const unsigned char *raw, size_t n, char **out) {
    *out = NULL;
    unsigned char key[TANGSTD__MFA_KEY_LEN];
    tangine_error *err = tangstd__mfa_sub_key(key_env, domain, "totp-secret v1", key);
    if (err) return err;
    size_t total = NONCE_LEN + n + TAG_LEN;
    unsigned char *sealed = malloc(total);
    char *aad = tangstd__mfa_secret_aad(domain, user_id);
    if (!sealed || !aad) {
        err = tangine_errorf("out of memory");
    } else if (!tangstd__mfa_rand_hook(sealed, NONCE_LEN)) {
        err = tangine_errorf("mfa: random source failed");
    } else if (!gcm(true, key, sealed, aad, raw, n, sealed + NONCE_LEN, sealed + NONCE_LEN + n)) {
        err = tangine_errorf("mfa: encryption failed");
    } else {
        char *b = tangstd__base64_encode(sealed, total, TANGSTD__B64_STD);
        *out = b ? tangstd__sprintf("%s%s", TANGSTD__MFA_ENC_PREFIX, b) : NULL;
        free(b);
        if (!*out) err = tangine_errorf("out of memory");
    }
    free(sealed);
    free(aad);
    OPENSSL_cleanse(key, sizeof key);
    return err;
}

tangine_error *tangstd__mfa_decrypt_secret(const char *key_env, const char *domain, int64_t user_id, const char *enc,
                                            unsigned char **out, size_t *out_n) {
    *out = NULL;
    *out_n = 0;
    size_t plen = strlen(TANGSTD__MFA_ENC_PREFIX);
    if (strncmp(enc, TANGSTD__MFA_ENC_PREFIX, plen) != 0) return tangine_errorf("mfa: unknown totp secret format");
    size_t n = 0;
    unsigned char *data = tangstd__base64_decode(enc + plen, strlen(enc + plen), TANGSTD__B64_STD, &n);
    if (!data) return tangine_errorf("illegal base64 data");
    unsigned char key[TANGSTD__MFA_KEY_LEN];
    tangine_error *err = tangstd__mfa_sub_key(key_env, domain, "totp-secret v1", key);
    if (err) {
        free(data);
        return err;
    }
    if (n < NONCE_LEN) {
        err = tangine_errorf("mfa: totp secret too short");
    } else if (n < NONCE_LEN + TAG_LEN) {
        err = tangine_errorf("cipher: message authentication failed");
    } else {
        size_t ct = n - NONCE_LEN - TAG_LEN;
        unsigned char *plain = malloc(ct + 1);
        char *aad = tangstd__mfa_secret_aad(domain, user_id);
        if (!plain || !aad) {
            err = tangine_errorf("out of memory");
        } else if (!gcm(false, key, data, aad, data + NONCE_LEN, ct, plain, data + NONCE_LEN + ct)) {
            err = tangine_errorf("cipher: message authentication failed");
        } else {
            plain[ct] = '\0';
            *out = plain;
            *out_n = ct;
            plain = NULL;
        }
        if (plain) OPENSSL_cleanse(plain, ct);
        free(plain);
        free(aad);
    }
    free(data);
    OPENSSL_cleanse(key, sizeof key);
    return err;
}
