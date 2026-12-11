#define _POSIX_C_SOURCE 200809L
#include <tangostd/redact.h>

#include <locale.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wctype.h>

const char tangostd_redact_redacted[] = "[REDACTED]";

/* strings.ToLower 대응. 유니코드 소문자는 C.UTF-8 로캘의 towlower_l로 구한다
   (로캘을 만들 수 없으면 ASCII만 바꾼다). 잘못된 UTF-8 바이트는 Go처럼 U+FFFD가 된다. */
static locale_t utf8_locale = (locale_t)0;
static pthread_once_t utf8_once = PTHREAD_ONCE_INIT;

static void utf8_init(void) { utf8_locale = newlocale(LC_CTYPE_MASK, "C.UTF-8", (locale_t)0); }

static uint32_t decode(const unsigned char *s, size_t n, size_t *w) {
    unsigned char c = s[0];
    *w = 1;
    if (c < 0x80) return c;
    size_t need;
    uint32_t r, min;
    if (c >= 0xC2 && c <= 0xDF) { need = 1; r = c & 0x1F; min = 0x80; }
    else if (c >= 0xE0 && c <= 0xEF) { need = 2; r = c & 0x0F; min = 0x800; }
    else if (c >= 0xF0 && c <= 0xF4) { need = 3; r = c & 0x07; min = 0x10000; }
    else return 0xFFFD;
    if (n < need + 1) return 0xFFFD;
    for (size_t i = 1; i <= need; i++) {
        if ((s[i] & 0xC0) != 0x80) return 0xFFFD;
        r = (r << 6) | (s[i] & 0x3F);
    }
    if (r < min || r > 0x10FFFF || (r >= 0xD800 && r <= 0xDFFF)) return 0xFFFD;
    *w = need + 1;
    return r;
}

static size_t encode(uint32_t r, char *out) {
    if (r < 0x80) { out[0] = (char)r; return 1; }
    if (r < 0x800) { out[0] = (char)(0xC0 | r >> 6); out[1] = (char)(0x80 | (r & 0x3F)); return 2; }
    if (r < 0x10000) {
        out[0] = (char)(0xE0 | r >> 12);
        out[1] = (char)(0x80 | ((r >> 6) & 0x3F));
        out[2] = (char)(0x80 | (r & 0x3F));
        return 3;
    }
    out[0] = (char)(0xF0 | r >> 18);
    out[1] = (char)(0x80 | ((r >> 12) & 0x3F));
    out[2] = (char)(0x80 | ((r >> 6) & 0x3F));
    out[3] = (char)(0x80 | (r & 0x3F));
    return 4;
}

static uint32_t lower_rune(uint32_t r) {
    if (r < 0x80) return (r >= 'A' && r <= 'Z') ? r + ('a' - 'A') : r;
    pthread_once(&utf8_once, utf8_init);
    if (utf8_locale == (locale_t)0) return r;
    wint_t l = towlower_l((wint_t)r, utf8_locale);
    return (l > 0x10FFFF || (l >= 0xD800 && l <= 0xDFFF)) ? r : (uint32_t)l;
}

/* 새로 할당한 소문자 키(호출자 free). 할당 실패 시 NULL. */
static char *to_lower(const char *s) {
    size_t n = strlen(s);
    char *out = malloc(n * 3 + 1); /* 바이트 하나가 U+FFFD(3바이트)로 늘 수 있다 */
    if (!out) return NULL;
    const unsigned char *u = (const unsigned char *)s;
    size_t i = 0, o = 0;
    while (i < n) {
        size_t w;
        uint32_t r = decode(u + i, n - i, &w);
        o += encode(lower_rune(r), out + o);
        i += w;
    }
    out[o] = '\0';
    return out;
}

/* ReplaceAttr: 소문자로 바꾼 키가 sensitive_keys에 있으면 값을 Redacted로 가린다 */
toulmin_value *tangostd_redact_replace_attr(const char *const *sensitive_keys, size_t n_keys, const char *key,
                                            toulmin_value *value) {
    bool hit = false;
    char *lower = to_lower(key ? key : "");
    if (!lower) return NULL;
    for (size_t i = 0; i < n_keys && !hit; i++) hit = sensitive_keys[i] && strcmp(sensitive_keys[i], lower) == 0;
    free(lower);
    if (hit) return toulmin_value_string(tangostd_redact_redacted);
    return value ? toulmin_value_retain(value) : toulmin_value_nil();
}
