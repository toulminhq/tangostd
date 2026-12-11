#define _POSIX_C_SOURCE 200809L
#include "internal.h"

#include <stdlib.h>
#include <string.h>

static const char STD[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
static const char URL[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

char *tangostd__base64_encode(const void *p, size_t n, tangostd__b64 enc) {
    const unsigned char *s = p;
    const char *a = (enc == TANGOSTD__B64_URL || enc == TANGOSTD__B64_RAW_URL) ? URL : STD;
    bool pad = enc == TANGOSTD__B64_STD || enc == TANGOSTD__B64_URL;
    char *out = malloc((n + 2) / 3 * 4 + 1);
    if (!out) return NULL;
    size_t o = 0, i = 0;
    for (; i + 2 < n; i += 3) {
        unsigned v = (unsigned)s[i] << 16 | (unsigned)s[i + 1] << 8 | s[i + 2];
        out[o++] = a[v >> 18 & 63]; out[o++] = a[v >> 12 & 63]; out[o++] = a[v >> 6 & 63]; out[o++] = a[v & 63];
    }
    if (n - i == 1) {
        unsigned v = (unsigned)s[i] << 16;
        out[o++] = a[v >> 18 & 63]; out[o++] = a[v >> 12 & 63];
        if (pad) { out[o++] = '='; out[o++] = '='; }
    } else if (n - i == 2) {
        unsigned v = (unsigned)s[i] << 16 | (unsigned)s[i + 1] << 8;
        out[o++] = a[v >> 18 & 63]; out[o++] = a[v >> 12 & 63]; out[o++] = a[v >> 6 & 63];
        if (pad) out[o++] = '=';
    }
    out[o] = '\0';
    return out;
}

unsigned char *tangostd__base64_decode(const char *s, size_t n, tangostd__b64 enc, size_t *out_n) {
    const char *a = (enc == TANGOSTD__B64_URL || enc == TANGOSTD__B64_RAW_URL) ? URL : STD;
    bool pad = enc == TANGOSTD__B64_STD || enc == TANGOSTD__B64_URL;
    /* Go는 \r \n을 건너뛴다 */
    char *c = malloc(n + 1);
    if (!c) return NULL;
    size_t m = 0;
    for (size_t i = 0; i < n; i++)
        if (s[i] != '\r' && s[i] != '\n') c[m++] = s[i];
    size_t body = m;
    if (pad) {
        if (m % 4) { free(c); return NULL; }
        while (body > 0 && c[body - 1] == '=' && m - body < 2) body--;
        if (body > 0 && c[body - 1] == '=') { free(c); return NULL; }
    } else if (m % 4 == 1) { free(c); return NULL; }
    if (body % 4 == 1) { free(c); return NULL; }
    if (pad && m - body != (4 - body % 4) % 4) { free(c); return NULL; }
    unsigned char *out = malloc(body / 4 * 3 + 3 + 1);
    if (!out) { free(c); return NULL; }
    size_t o = 0;
    unsigned acc = 0;
    int bits = 0;
    for (size_t i = 0; i < body; i++) {
        const char *q = c[i] ? strchr(a, c[i]) : NULL;
        if (!q) { free(c); free(out); return NULL; }
        acc = acc << 6 | (unsigned)(q - a);
        bits += 6;
        if (bits >= 8) { bits -= 8; out[o++] = (unsigned char)(acc >> bits & 0xFF); }
    }
    /* 남은 비트가 0이 아니면 Go는 CorruptInputError(엄격 모드 아님: 허용). */
    free(c);
    out[o] = '\0';
    *out_n = o;
    return out;
}

char *tangostd__hex_encode(const void *p, size_t n) {
    static const char hex[] = "0123456789abcdef";
    const unsigned char *s = p;
    char *out = malloc(n * 2 + 1);
    if (!out) return NULL;
    for (size_t i = 0; i < n; i++) { out[2 * i] = hex[s[i] >> 4]; out[2 * i + 1] = hex[s[i] & 15]; }
    out[n * 2] = '\0';
    return out;
}
