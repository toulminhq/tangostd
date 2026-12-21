#define _POSIX_C_SOURCE 200809L
#include <tangstd/crypto.h>

#include <stdlib.h>
#include <string.h>

#include <openssl/crypto.h>
#include <openssl/evp.h>

#include "../internal/internal.h"
#include "crypto_internal.h"

static const EVP_CIPHER *gcm_cipher(size_t key_n) {
    switch (key_n) {
    case 16: return EVP_aes_128_gcm();
    case 24: return EVP_aes_192_gcm();
    case 32: return EVP_aes_256_gcm();
    default: return NULL;
    }
}

/* gcm.Open(nil, nonce, sealed, nil). 태그가 맞지 않거나 sealed가 태그보다 짧으면 Go errOpen. */
static tangine_error *open_gcm(const EVP_CIPHER *c, const unsigned char *key, const unsigned char *nonce,
                               const unsigned char *sealed, size_t sealed_n, unsigned char **out, size_t *out_n) {
    *out = NULL;
    if (sealed_n < 16) return tangine_errorf("cipher: message authentication failed");
    size_t ct_n = sealed_n - 16;
    unsigned char *buf = malloc(ct_n + 1);
    if (!buf) return tangine_errorf("out of memory");
    unsigned char tag[16];
    memcpy(tag, sealed + ct_n, 16);
    EVP_CIPHER_CTX *cx = EVP_CIPHER_CTX_new();
    int len = 0, fin = 0;
    bool ok = cx && EVP_DecryptInit_ex(cx, c, NULL, key, nonce) == 1 &&
              (ct_n == 0 || EVP_DecryptUpdate(cx, buf, &len, sealed, (int)ct_n) == 1) &&
              EVP_CIPHER_CTX_ctrl(cx, EVP_CTRL_GCM_SET_TAG, 16, tag) == 1 &&
              EVP_DecryptFinal_ex(cx, buf + len, &fin) == 1;
    EVP_CIPHER_CTX_free(cx);
    if (!ok) { free(buf); return tangine_errorf("cipher: message authentication failed"); }
    *out = buf;
    *out_n = (size_t)len + (size_t)fin;
    return NULL;
}

tangine_error *tangstd_crypto_decrypt(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    char *ciphertext;
    tangine_error *err = tangstd__arg_string(ctx, specs, n_specs, "ciphertext", &ciphertext);
    if (err) return err;
    char *key;
    err = tangstd__arg_string(ctx, specs, n_specs, "key", &key);
    if (err) { free(ciphertext); return err; }
    unsigned char *data;
    size_t dn;
    err = tangstd__crypto_base64_decode(ciphertext, strlen(ciphertext), &data, &dn);
    free(ciphertext);
    if (err) { free(key); return err; }
    unsigned char *kb;
    size_t kn;
    err = tangstd__crypto_hex_decode(key, strlen(key), &kb, &kn);
    free(key);
    if (err) { free(data); return err; }
    const EVP_CIPHER *c = gcm_cipher(kn);
    unsigned char *pt = NULL;
    size_t pn = 0;
    if (!c) err = tangine_errorf("crypto/aes: invalid key size %zu", kn);
    else if (dn < 12) err = tangine_errorf("ciphertext too short");
    else err = open_gcm(c, kb, data, data + 12, dn - 12, &pt, &pn);
    OPENSSL_cleanse(kb, kn);
    free(kb);
    free(data);
    if (err) return err;
    tangine_value *v = tangine_value_string_n((const char *)pt, pn);
    OPENSSL_cleanse(pt, pn);
    free(pt);
    return tangine_specs_set(ctx, specs, n_specs, "plaintext", v);
}
