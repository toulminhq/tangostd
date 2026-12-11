#define _POSIX_C_SOURCE 200809L
#include <tangostd/crypto.h>

#include <stdlib.h>
#include <string.h>

#include <openssl/crypto.h>
#include <openssl/evp.h>

#include "../internal/internal.h"
#include "crypto_internal.h"

/* aes.NewCipher: 키 길이 16·24·32만 받는다 */
static const EVP_CIPHER *gcm_cipher(size_t key_n) {
    switch (key_n) {
    case 16: return EVP_aes_128_gcm();
    case 24: return EVP_aes_192_gcm();
    case 32: return EVP_aes_256_gcm();
    default: return NULL;
    }
}

/* gcm.Seal(nonce, nonce, plaintext, nil): nonce || 암호문 || 태그(16) */
static toulmin_error *seal(const unsigned char *key, size_t key_n, const unsigned char *pt, size_t pt_n,
                           unsigned char **out, size_t *out_n) {
    *out = NULL;
    const EVP_CIPHER *c = gcm_cipher(key_n);
    if (!c) return toulmin_errorf("crypto/aes: invalid key size %zu", key_n);
    unsigned char *buf = malloc(12 + pt_n + 16);
    if (!buf) return toulmin_errorf("out of memory");
    toulmin_error *err = tangostd__crypto_rand(buf, 12);
    if (err) { free(buf); return err; }
    EVP_CIPHER_CTX *cx = EVP_CIPHER_CTX_new();
    int len = 0, fin = 0;
    bool ok = cx && EVP_EncryptInit_ex(cx, c, NULL, key, buf) == 1 &&
              (pt_n == 0 || EVP_EncryptUpdate(cx, buf + 12, &len, pt, (int)pt_n) == 1) &&
              EVP_EncryptFinal_ex(cx, buf + 12 + len, &fin) == 1 &&
              EVP_CIPHER_CTX_ctrl(cx, EVP_CTRL_GCM_GET_TAG, 16, buf + 12 + len + fin) == 1;
    EVP_CIPHER_CTX_free(cx);
    if (!ok) { free(buf); return toulmin_errorf("crypto/cipher: AES-GCM seal failed"); }
    *out = buf;
    *out_n = 12 + (size_t)len + (size_t)fin + 16;
    return NULL;
}

toulmin_error *tangostd_crypto_encrypt(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    toulmin_value *pv;
    toulmin_error *err = toulmin_arg(ctx, specs, n_specs, "plaintext", TOULMIN_VALUE_STRING, &pv);
    if (err) return err;
    char *key;
    err = tangostd__arg_string(ctx, specs, n_specs, "key", &key);
    if (err) { toulmin_value_release(pv); return err; }
    unsigned char *kb;
    size_t kn;
    err = tangostd__crypto_hex_decode(key, strlen(key), &kb, &kn);
    free(key);
    if (err) { toulmin_value_release(pv); return err; }
    size_t pn;
    const char *pt = toulmin_value_as_string(pv, &pn);
    unsigned char *sealed;
    size_t sn;
    err = seal(kb, kn, (const unsigned char *)pt, pn, &sealed, &sn);
    OPENSSL_cleanse(kb, kn);
    free(kb);
    toulmin_value_release(pv);
    if (err) return err;
    char *b64 = tangostd__base64_encode(sealed, sn, TANGOSTD__B64_STD);
    free(sealed);
    if (!b64) return toulmin_errorf("out of memory");
    toulmin_value *v = toulmin_value_string(b64);
    free(b64);
    return toulmin_specs_set(ctx, specs, n_specs, "ciphertext", v);
}
