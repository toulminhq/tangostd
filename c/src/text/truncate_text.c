#define _POSIX_C_SOURCE 200809L
#include <tangstd/text.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Go utf8.DecodeRuneInString 규칙으로 한 rune의 너비를 돌려준다. 틀린 바이트열이면 *valid=false, 너비 1. */
static size_t rune_width(const unsigned char *s, size_t n, bool *valid) {
    unsigned char c = s[0];
    *valid = true;
    if (c < 0x80) return 1;
    size_t w;
    unsigned char lo = 0x80, hi = 0xBF;
    if (c >= 0xC2 && c <= 0xDF) w = 2;
    else if (c >= 0xE0 && c <= 0xEF) { w = 3; if (c == 0xE0) lo = 0xA0; if (c == 0xED) hi = 0x9F; }
    else if (c >= 0xF0 && c <= 0xF4) { w = 4; if (c == 0xF0) lo = 0x90; if (c == 0xF4) hi = 0x8F; }
    else { *valid = false; return 1; }
    if (n < w || s[1] < lo || s[1] > hi) { *valid = false; return 1; }
    for (size_t i = 2; i < w; i++)
        if (s[i] < 0x80 || s[i] > 0xBF) { *valid = false; return 1; }
    return w;
}

/* TruncateText: text를 rune 단위로 max-length까지 잘라 truncated로 쓴다. */
tangine_error *tangstd_text_truncate_text(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                           void *user_data) {
    (void)user_data;
    tangine_value *tv = NULL, *mv = NULL, *sv = NULL;
    tangine_error *err = tangine_arg(ctx, specs, n_specs, "text", TANGINE_VALUE_STRING, &tv);
    if (!err) err = tangine_arg(ctx, specs, n_specs, "max-length", TANGINE_VALUE_INT, &mv);
    int64_t max = mv ? tangine_value_as_int(mv) : 0;
    if (!err && max < 0) err = tangine_errorf("text: max-length must not be negative, got %lld", (long long)max);
    if (!err) err = tangine_opt_arg(ctx, specs, n_specs, "suffix", TANGINE_VALUE_STRING, &sv);
    if (err) {
        tangine_value_release(tv);
        tangine_value_release(mv);
        tangine_value_release(sv);
        return err;
    }
    size_t n, suf_n = 0;
    const unsigned char *text = (const unsigned char *)tangine_value_as_string(tv, &n);
    const char *suffix = sv ? tangine_value_as_string(sv, &suf_n) : "";
    if (suf_n == 0) {
        suffix = "...";
        suf_n = 3;
    }

    /* rune 수가 max 이하면 그대로 쓴다. */
    uint64_t runes = 0;
    bool valid;
    for (size_t i = 0; i < n; runes++) i += rune_width(text + i, n - i, &valid);
    if (runes <= (uint64_t)max) {
        tangine_value_release(mv);
        tangine_value_release(sv);
        return tangine_specs_set(ctx, specs, n_specs, "truncated", tv);
    }

    /* 앞 max rune: 틀린 바이트는 U+FFFD(3바이트)가 되므로 최대 3*max 바이트 + suffix. */
    char *out = malloc((size_t)max * 3 + suf_n + 1);
    if (!out) err = tangine_errorf("out of memory");
    size_t o = 0;
    for (size_t i = 0, k = 0; out && k < (uint64_t)max; k++) {
        size_t w = rune_width(text + i, n - i, &valid);
        if (valid) {
            memcpy(out + o, text + i, w);
            o += w;
        } else {
            memcpy(out + o, "\xEF\xBF\xBD", 3);
            o += 3;
        }
        i += w;
    }
    if (out) {
        memcpy(out + o, suffix, suf_n);
        o += suf_n;
    }
    tangine_value_release(tv);
    tangine_value_release(mv);
    tangine_value_release(sv);
    if (err) return err;
    tangine_value *res = tangine_value_string_n(out, o);
    free(out);
    if (!res) return tangine_errorf("out of memory");
    return tangine_specs_set(ctx, specs, n_specs, "truncated", res);
}
