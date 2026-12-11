#define _POSIX_C_SOURCE 200809L
#include "client_internal.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Go utf8.DecodeRuneInString과 같은 규칙: 틀린 바이트열은 (-1, 1). 너비를 돌려주고 *r에 코드 포인트. */
static size_t decode_rune(const unsigned char *s, size_t n, int32_t *r) {
    unsigned char c = s[0];
    if (c < 0x80) { *r = c; return 1; }
    size_t w;
    unsigned char lo = 0x80, hi = 0xBF;
    if (c >= 0xC2 && c <= 0xDF) w = 2;
    else if (c >= 0xE0 && c <= 0xEF) { w = 3; if (c == 0xE0) lo = 0xA0; if (c == 0xED) hi = 0x9F; }
    else if (c >= 0xF0 && c <= 0xF4) { w = 4; if (c == 0xF0) lo = 0x90; if (c == 0xF4) hi = 0x8F; }
    else { *r = -1; return 1; }
    if (n < w || s[1] < lo || s[1] > hi) { *r = -1; return 1; }
    for (size_t i = 2; i < w; i++)
        if (s[i] < 0x80 || s[i] > 0xBF) { *r = -1; return 1; }
    int32_t v = c & (w == 2 ? 0x1F : w == 3 ? 0x0F : 0x07);
    for (size_t i = 1; i < w; i++) v = (v << 6) | (s[i] & 0x3F);
    *r = v;
    return w;
}

static bool valid_utf8(const unsigned char *s, size_t n) {
    for (size_t i = 0; i < n;) {
        int32_t r;
        size_t w = decode_rune(s + i, n - i, &r);
        if (r < 0) return false;
        i += w;
    }
    return true;
}

size_t tangostd__client_truncate_utf8(const char *s, size_t n, size_t max) {
    if (n <= max) return n;
    n = max;
    while (n > 0 && !valid_utf8((const unsigned char *)s, n)) n--;
    return n;
}

/* unicode.IsSpace */
static bool is_space(int32_t r) {
    switch (r) {
    case '\t': case '\n': case '\v': case '\f': case '\r': case ' ': case 0x85: case 0xA0:
    case 0x1680: case 0x2028: case 0x2029: case 0x202F: case 0x205F: case 0x3000:
        return true;
    default:
        return r >= 0x2000 && r <= 0x200A;
    }
}

/* strings.TrimSpace: [*start, *end) */
static void trim_space(const char *s, size_t n, size_t *start, size_t *end) {
    const unsigned char *u = (const unsigned char *)s;
    size_t i = 0, first = n, last = 0;
    while (i < n) {
        int32_t r;
        size_t w = decode_rune(u + i, n - i, &r);
        if (!is_space(r)) {
            if (first == n) first = i;
            last = i + w;
        }
        i += w;
    }
    if (first == n) first = last = 0;
    *start = first;
    *end = last;
}

/* OptArg[string]: 없으면 "". 성공 시 *out에 NUL 종료 복사본(호출자 free), *len에 길이. */
static toulmin_error *opt_string(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, const char *name,
                                 char **out, size_t *len) {
    *out = NULL;
    *len = 0;
    toulmin_value *v = NULL;
    toulmin_error *err = toulmin_opt_arg(ctx, specs, n_specs, name, TOULMIN_VALUE_STRING, &v);
    if (err) return err;
    const char *s = v ? toulmin_value_as_string(v, len) : "";
    *out = malloc(*len + 1);
    if (*out) {
        memcpy(*out, s, *len);
        (*out)[*len] = '\0';
    }
    toulmin_value_release(v);
    return *out ? NULL : toulmin_errorf("out of memory");
}

/* Describe: ip·user-agent를 잘라 다듬고 브라우저·OS·기기 종류를 알아내 info 맵으로 쓴다. */
toulmin_error *tangostd_client_describe(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                        void *user_data) {
    (void)user_data;
    char *ip = NULL, *ua = NULL;
    size_t ip_n, ua_n;
    toulmin_error *err = opt_string(ctx, specs, n_specs, "ip", &ip, &ip_n);
    if (!err) err = opt_string(ctx, specs, n_specs, "user-agent", &ua, &ua_n);
    if (err) {
        free(ip);
        return err;
    }
    size_t a, b;
    trim_space(ua, ua_n, &a, &b);
    memmove(ua, ua + a, b - a);
    ua_n = tangostd__client_truncate_utf8(ua, b - a, 512);
    ua[ua_n] = '\0';
    ip_n = tangostd__client_truncate_utf8(ip, ip_n, 45);
    const char *os = tangostd__client_os_of(ua);

    toulmin_value *info = toulmin_value_map();
    bool ok = info && toulmin_value_map_set(info, "ip", toulmin_value_string_n(ip, ip_n)) == TOULMIN_OK &&
              toulmin_value_map_set(info, "user-agent", toulmin_value_string_n(ua, ua_n)) == TOULMIN_OK &&
              toulmin_value_map_set(info, "browser", toulmin_value_string(tangostd__client_browser_of(ua))) == TOULMIN_OK &&
              toulmin_value_map_set(info, "os", toulmin_value_string(os)) == TOULMIN_OK &&
              toulmin_value_map_set(info, "device-type", toulmin_value_string(tangostd__client_device_of(ua, os))) ==
                  TOULMIN_OK;
    free(ip);
    free(ua);
    if (!ok) {
        toulmin_value_release(info);
        return toulmin_errorf("out of memory");
    }
    return toulmin_specs_set(ctx, specs, n_specs, "info", info);
}
