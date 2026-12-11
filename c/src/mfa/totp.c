#define _POSIX_C_SOURCE 200809L
#include "mfa_internal.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/hmac.h>

#include "../internal/internal.h"

#define RAW_SECRET_LEN 20

char *tangostd__mfa_b32_encode(const unsigned char *p, size_t n, const char *alphabet) {
    char *out = malloc((n * 8 + 4) / 5 + 1);
    if (!out) return NULL;
    size_t o = 0;
    unsigned acc = 0;
    int bits = 0;
    for (size_t i = 0; i < n; i++) {
        acc = (acc << 8 | p[i]) & 0xFFFF;
        bits += 8;
        while (bits >= 5) {
            out[o++] = alphabet[(acc >> (bits - 5)) & 31];
            bits -= 5;
        }
    }
    if (bits > 0) out[o++] = alphabet[(acc << (5 - bits)) & 31];
    out[o] = '\0';
    return out;
}

void tangostd__mfa_totp_code(const unsigned char *key, size_t key_n, int64_t step, char out[7]) {
    unsigned char msg[8];
    uint64_t s = (uint64_t)step;
    for (int i = 7; i >= 0; i--) {
        msg[i] = (unsigned char)(s & 0xFF);
        s >>= 8;
    }
    unsigned char sum[EVP_MAX_MD_SIZE];
    unsigned int len = 0;
    if (!HMAC(EVP_sha1(), key, (int)key_n, msg, sizeof msg, sum, &len) || len < 20) {
        /* HMAC-SHA1은 실패하지 않는다. 실패하면 어떤 코드와도 맞지 않게 한다. */
        memcpy(out, "------", 7);
        return;
    }
    unsigned off = sum[len - 1] & 0x0F;
    uint32_t bin = ((uint32_t)sum[off] << 24 | (uint32_t)sum[off + 1] << 16 | (uint32_t)sum[off + 2] << 8 |
                    (uint32_t)sum[off + 3]) &
                   0x7FFFFFFF;
    snprintf(out, 7, "%06u", (unsigned)(bin % 1000000));
}

int64_t tangostd__mfa_match_step(const unsigned char *key, size_t key_n, const char *code, int64_t cur, int64_t last_used) {
    int64_t matched = -1;
    size_t n = strlen(code);
    for (int64_t step = cur - 1; step <= cur + 1; step++) {
        if (step <= last_used) continue;
        char c[7];
        tangostd__mfa_totp_code(key, key_n, step, c);
        if (n == 6 && CRYPTO_memcmp(c, code, 6) == 0) matched = step;
    }
    return matched;
}

/* --- url.PathEscape / url.QueryEscape --- */

static bool unreserved(unsigned char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' ||
           c == '.' || c == '~';
}

static void url_escape(tangostd__buf *b, const char *s, bool path) {
    static const char hex[] = "0123456789ABCDEF";
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        unsigned char c = *p;
        if (unreserved(c) || (path && strchr("$&+:=@", c))) {
            tangostd__buf_putc(b, (char)c);
        } else if (!path && c == ' ') {
            tangostd__buf_putc(b, '+');
        } else {
            tangostd__buf_putc(b, '%');
            tangostd__buf_putc(b, hex[c >> 4]);
            tangostd__buf_putc(b, hex[c & 15]);
        }
    }
}

toulmin_error *tangostd_mfa_new_totp_secret(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                            void *user_data) {
    (void)user_data;
    int64_t user_id = 0;
    char *account = NULL, *issuer = NULL, *key_env = NULL, *domain = NULL, *enc = NULL, *secret = NULL;
    toulmin_error *err = tangostd__arg_int(ctx, specs, n_specs, "user-id", &user_id);
    if (!err) err = tangostd__arg_string(ctx, specs, n_specs, "account-name", &account);
    if (!err) err = tangostd__arg_string(ctx, specs, n_specs, "issuer", &issuer);
    if (!err) err = tangostd__mfa_key_inputs(ctx, specs, n_specs, &key_env, &domain);
    if (!err && user_id <= 0) err = toulmin_errorf("mfa: user id required");
    unsigned char raw[RAW_SECRET_LEN];
    if (!err && !tangostd__mfa_rand_hook(raw, sizeof raw)) err = toulmin_errorf("mfa: random source failed");
    if (!err) err = tangostd__mfa_encrypt_secret(key_env, domain, user_id, raw, sizeof raw, &enc);
    if (!err) {
        secret = tangostd__mfa_b32_encode(raw, sizeof raw, TANGOSTD__MFA_B32_STD);
        if (!secret) err = toulmin_errorf("out of memory");
    }
    char *uri = NULL;
    if (!err) {
        /* q.Encode()는 키를 정렬한다: algorithm, digits, issuer, period, secret */
        tangostd__buf b = {0};
        char *label = tangostd__sprintf("%s:%s", issuer, account);
        tangostd__buf_puts(&b, "otpauth://totp/");
        if (label) url_escape(&b, label, true);
        else b.failed = true;
        tangostd__buf_printf(&b, "?algorithm=SHA1&digits=%d&issuer=", TANGOSTD__MFA_TOTP_DIGITS);
        url_escape(&b, issuer, false);
        tangostd__buf_printf(&b, "&period=%d&secret=", TANGOSTD__MFA_TOTP_PERIOD);
        url_escape(&b, secret, false);
        free(label);
        uri = tangostd__buf_take(&b);
        if (!uri) err = toulmin_errorf("out of memory");
    }
    if (!err) err = toulmin_specs_set(ctx, specs, n_specs, "secret", toulmin_value_string(secret));
    if (!err) err = toulmin_specs_set(ctx, specs, n_specs, "secret-enc", toulmin_value_string(enc));
    if (!err) err = toulmin_specs_set(ctx, specs, n_specs, "otpauth-uri", toulmin_value_string(uri));
    OPENSSL_cleanse(raw, sizeof raw);
    free(account);
    free(issuer);
    free(key_env);
    free(domain);
    free(enc);
    free(secret);
    free(uri);
    return err;
}

/* code: TrimSpace 후 " " 제거 (호출자 free) */
static char *clean_code(const char *code) {
    size_t a = 0, b = strlen(code);
    while (a < b && strchr(" \t\n\r\v\f", code[a])) a++;
    while (b > a && strchr(" \t\n\r\v\f", code[b - 1])) b--;
    char *out = malloc(b - a + 1);
    if (!out) return NULL;
    size_t o = 0;
    for (size_t i = a; i < b; i++)
        if (code[i] != ' ') out[o++] = code[i];
    out[o] = '\0';
    return out;
}

static bool all_digits(const char *s) {
    for (; *s; s++)
        if (*s < '0' || *s > '9') return false;
    return true;
}

toulmin_error *tangostd_mfa_check_totp(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                       void *user_data) {
    (void)user_data;
    int64_t user_id = 0, last_used = 0;
    char *secret_enc = NULL, *code = NULL, *key_env = NULL, *domain = NULL, *cleaned = NULL;
    unsigned char *key = NULL;
    size_t key_n = 0;
    toulmin_error *err = tangostd__arg_int(ctx, specs, n_specs, "user-id", &user_id);
    if (!err) err = tangostd__arg_string(ctx, specs, n_specs, "secret-enc", &secret_enc);
    if (!err) err = tangostd__arg_string(ctx, specs, n_specs, "code", &code);
    if (!err) err = tangostd__arg_int(ctx, specs, n_specs, "last-used-step", &last_used);
    if (!err) err = tangostd__mfa_key_inputs(ctx, specs, n_specs, &key_env, &domain);
    if (!err) err = tangostd__mfa_decrypt_secret(key_env, domain, user_id, secret_enc, &key, &key_n);
    if (!err) {
        cleaned = clean_code(code);
        if (!cleaned) err = toulmin_errorf("out of memory");
    }
    if (!err) {
        int64_t matched = -1;
        if (strlen(cleaned) == TANGOSTD__MFA_TOTP_DIGITS && all_digits(cleaned)) {
            int64_t ns = tangostd__now();
            int64_t sec = ns / 1000000000 - (ns % 1000000000 < 0); /* time.Unix(): 내림 */
            matched = tangostd__mfa_match_step(key, key_n, cleaned, sec / TANGOSTD__MFA_TOTP_PERIOD, last_used);
        }
        err = toulmin_specs_set(ctx, specs, n_specs, "failed", toulmin_value_bool(matched < 0));
        if (!err) err = toulmin_specs_set(ctx, specs, n_specs, "step", toulmin_value_int(matched > 0 ? matched : 0));
    }
    if (key) OPENSSL_cleanse(key, key_n);
    free(key);
    free(secret_enc);
    free(code);
    free(cleaned);
    free(key_env);
    free(domain);
    return err;
}
