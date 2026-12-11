#define _POSIX_C_SOURCE 200809L
#include "crypto_internal.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/rand.h>

/* --- crypto/rand --- */
toulmin_error *(*tangostd__crypto_rand_hook)(unsigned char *p, size_t n) = NULL;

toulmin_error *tangostd__crypto_rand(unsigned char *p, size_t n) {
    if (tangostd__crypto_rand_hook) return tangostd__crypto_rand_hook(p, n);
    if (n > 0 && RAND_bytes(p, (int)n) != 1) return toulmin_errorf("crypto/rand: RAND_bytes failed");
    return NULL;
}

/* --- encoding/hex --- */
static int hex_val(unsigned char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* InvalidByteError: fmt.Sprintf("encoding/hex: invalid byte: %#U", rune(b)) */
static toulmin_error *hex_invalid_byte(unsigned char b) {
    /* strconv.IsPrint(rune(b)) for b < 0x100: 0x20–0x7E, 0xA1–0xFF except 0xAD */
    bool printable = (b >= 0x20 && b <= 0x7E) || (b >= 0xA1 && b != 0xAD);
    if (!printable) return toulmin_errorf("encoding/hex: invalid byte: U+%04X", b);
    if (b < 0x80) return toulmin_errorf("encoding/hex: invalid byte: U+%04X '%c'", b, b);
    char u[3] = {(char)(0xC0 | (b >> 6)), (char)(0x80 | (b & 0x3F)), 0};
    return toulmin_errorf("encoding/hex: invalid byte: U+%04X '%s'", b, u);
}

toulmin_error *tangostd__crypto_hex_decode(const char *s, size_t n, unsigned char **out, size_t *out_n) {
    *out = NULL;
    *out_n = 0;
    const unsigned char *u = (const unsigned char *)s;
    unsigned char *dst = malloc(n / 2 + 1);
    if (!dst) return toulmin_errorf("out of memory");
    size_t i = 0;
    for (; i + 1 < n; i += 2) {
        int a = hex_val(u[i]);
        if (a < 0) { free(dst); return hex_invalid_byte(u[i]); }
        int b = hex_val(u[i + 1]);
        if (b < 0) { free(dst); return hex_invalid_byte(u[i + 1]); }
        dst[i / 2] = (unsigned char)(a << 4 | b);
    }
    if (n % 2 == 1) {
        free(dst);
        if (hex_val(u[n - 1]) < 0) return hex_invalid_byte(u[n - 1]);
        return toulmin_errorf("encoding/hex: odd length hex string");
    }
    *out = dst;
    *out_n = n / 2;
    return NULL;
}

/* --- encoding/base64 (StdEncoding, Go decodeQuantum과 같은 오류 위치) --- */
static int b64_val(unsigned char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

static toulmin_error *b64_corrupt(size_t at) { return toulmin_errorf("illegal base64 data at input byte %zu", at); }

/* 한 덩어리(4자)를 푼다. *si를 옮기고 쓴 바이트 수를 *wrote에. 오류면 오류를 돌려준다. */
static toulmin_error *b64_quantum(const unsigned char *src, size_t len, size_t *si, unsigned char *dst, size_t *wrote) {
    unsigned dbuf[4] = {0, 0, 0, 0};
    size_t dlen = 4;
    toulmin_error *err = NULL;
    *wrote = 0;
    for (size_t j = 0; j < 4; j++) {
        if (*si == len) {
            if (j == 0) return NULL;
            return b64_corrupt(*si - j); /* 패딩이 있는 인코딩: 덩어리가 모자람 */
        }
        unsigned char in = src[(*si)++];
        int v = b64_val(in);
        if (v >= 0) { dbuf[j] = (unsigned)v; continue; }
        if (in == '\n' || in == '\r') { j--; continue; }
        if (in != '=') return b64_corrupt(*si - 1);
        if (j < 2) return b64_corrupt(*si - 1);
        if (j == 2) {
            while (*si < len && (src[*si] == '\n' || src[*si] == '\r')) (*si)++;
            if (*si == len) return b64_corrupt(len);
            if (src[*si] != '=') return b64_corrupt(*si - 1);
            (*si)++;
        }
        while (*si < len && (src[*si] == '\n' || src[*si] == '\r')) (*si)++;
        if (*si < len) err = b64_corrupt(*si);
        dlen = j;
        break;
    }
    unsigned val = dbuf[0] << 18 | dbuf[1] << 12 | dbuf[2] << 6 | dbuf[3];
    unsigned char b[3] = {(unsigned char)(val >> 16), (unsigned char)(val >> 8), (unsigned char)val};
    for (size_t k = 0; k + 1 < dlen; k++) dst[k] = b[k];
    *wrote = dlen - 1;
    return err;
}

toulmin_error *tangostd__crypto_base64_decode(const char *s, size_t n, unsigned char **out, size_t *out_n) {
    *out = NULL;
    *out_n = 0;
    unsigned char *dst = malloc(n / 4 * 3 + 4);
    if (!dst) return toulmin_errorf("out of memory");
    const unsigned char *src = (const unsigned char *)s;
    size_t si = 0, o = 0;
    while (si < n) {
        size_t w;
        toulmin_error *err = b64_quantum(src, n, &si, dst + o, &w);
        if (err) { free(dst); return err; }
        o += w;
    }
    *out = dst;
    *out_n = o;
    return NULL;
}

/* --- encoding/base32 (StdEncoding) --- */
static const char B32[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";

char *tangostd__crypto_base32_encode(const unsigned char *p, size_t n) {
    char *out = malloc((n * 8 + 4) / 5 + 1);
    if (!out) return NULL;
    size_t o = 0;
    unsigned acc = 0;
    int bits = 0;
    for (size_t i = 0; i < n; i++) {
        acc = (acc << 8 | p[i]) & 0xFFFF;
        bits += 8;
        while (bits >= 5) { bits -= 5; out[o++] = B32[(acc >> bits) & 31]; }
    }
    if (bits > 0) out[o++] = B32[(acc << (5 - bits)) & 31];
    out[o] = '\0';
    return out;
}

static int b32_val(unsigned char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= '2' && c <= '7') return c - '2' + 26;
    return -1;
}

/* base32.StdEncoding.DecodeString(패딩 있음): \r \n은 건너뛰고, 패딩 규칙은 Go decode와 같다. */
static bool b32_decode(const char *s, size_t n, unsigned char *dst, size_t *out_n) {
    char *src = malloc(n + 1);
    if (!src) return false;
    size_t len = 0;
    for (size_t i = 0; i < n; i++)
        if (s[i] != '\r' && s[i] != '\n') src[len++] = s[i];
    size_t pos = 0, o = 0;
    bool end = false, ok = true;
    while (ok && pos < len && !end) {
        unsigned dbuf[8] = {0};
        size_t dlen = 8;
        for (size_t j = 0; j < 8;) {
            if (pos == len) { ok = false; break; }
            unsigned char in = (unsigned char)src[pos++];
            size_t rest = len - pos;
            if (in == '=' && j >= 2 && rest < 8) {
                if (rest + j < 7) { ok = false; break; }
                for (size_t k = 0; k < 7 - j; k++)
                    if (rest > k && src[pos + k] != '=') { ok = false; break; }
                if (!ok) break;
                dlen = j;
                end = true;
                if (dlen == 1 || dlen == 3 || dlen == 6) ok = false;
                break;
            }
            int v = b32_val(in);
            if (v < 0) { ok = false; break; }
            dbuf[j++] = (unsigned)v;
        }
        if (!ok) break;
        /* 8×5비트 → 5바이트 중 dlen에 맞는 만큼 */
        uint64_t val = 0;
        for (int k = 0; k < 8; k++) val = val << 5 | dbuf[k];
        size_t nbytes = dlen * 5 / 8;
        for (size_t k = 0; k < nbytes; k++) dst[o++] = (unsigned char)(val >> (32 - 8 * k));
    }
    free(src);
    *out_n = o;
    return ok;
}

/* --- TOTP (pquerna/otp totp.GenerateCode, hotp.GenerateCodeCustom) --- */
bool tangostd__crypto_totp_code(const char *secret, int64_t unix_sec, char out[7]) {
    /* strings.TrimSpace(Unicode 공백 중 ASCII만 다룬다) */
    const char *s = secret;
    size_t n = strlen(s);
    while (n && isspace((unsigned char)*s)) { s++; n--; }
    while (n && isspace((unsigned char)s[n - 1])) n--;
    size_t padded = n % 8 ? n + (8 - n % 8) : n;
    char *up = malloc(padded + 1);
    unsigned char *key = malloc(padded / 8 * 5 + 1);
    if (!up || !key) { free(up); free(key); return false; }
    for (size_t i = 0; i < n; i++) up[i] = (char)toupper((unsigned char)s[i]);
    for (size_t i = n; i < padded; i++) up[i] = '=';
    up[padded] = '\0';
    size_t key_n;
    bool ok = b32_decode(up, padded, key, &key_n);
    free(up);
    if (!ok) { free(key); return false; }
    /* counter = floor(t / 30) */
    int64_t counter = unix_sec / 30;
    if (unix_sec % 30 != 0 && unix_sec < 0) counter--;
    unsigned char buf[8];
    uint64_t c = (uint64_t)counter;
    for (int i = 7; i >= 0; i--) { buf[i] = (unsigned char)(c & 0xFF); c >>= 8; }
    unsigned char sum[EVP_MAX_MD_SIZE];
    unsigned int sum_n = 0;
    unsigned char *r = HMAC(EVP_sha1(), key, (int)key_n, buf, sizeof buf, sum, &sum_n);
    free(key);
    if (!r || sum_n < 20) return false;
    unsigned off = sum[sum_n - 1] & 0xF;
    uint32_t value = ((uint32_t)(sum[off] & 0x7F) << 24) | ((uint32_t)sum[off + 1] << 16) |
                     ((uint32_t)sum[off + 2] << 8) | (uint32_t)sum[off + 3];
    unsigned code = value % 1000000u;
    for (int i = 5; i >= 0; i--) { out[i] = (char)('0' + code % 10); code /= 10; }
    out[6] = '\0';
    return true;
}
