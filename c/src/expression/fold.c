#define _POSIX_C_SOURCE 200809L
#include "expression_internal.h"

#include <locale.h>
#include <pthread.h>
#include <stdint.h>
#include <wctype.h>

/* strings.EqualFold 대응.
   Go는 유니코드 SimpleFold 궤도로 비교한다. C에는 그 표가 없으므로 C.UTF-8 로캘의 towlower_l·towupper_l로
   "소문자끼리 같거나 대문자끼리 같으면" 같다고 본다(σ·ς·Σ, K·k·U+212A 등). 터키어 İ(U+0130)·ı(U+0131)는
   Go SimpleFold에서 i와 묶이지 않으므로 제외한다. C.UTF-8 로캘을 만들 수 없으면 ASCII만 접는다. */

static locale_t utf8_locale = (locale_t)0;
static pthread_once_t utf8_once = PTHREAD_ONCE_INIT;

static void utf8_init(void) { utf8_locale = newlocale(LC_CTYPE_MASK, "C.UTF-8", (locale_t)0); }

/* utf8.DecodeRuneInString: 잘못된 바이트는 U+FFFD, 너비 1 */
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

static bool rune_fold_eq(uint32_t a, uint32_t b) {
    if (a == b) return true;
    if (a < 0x80 && b < 0x80) {
        if (a >= 'A' && a <= 'Z') a += 'a' - 'A';
        if (b >= 'A' && b <= 'Z') b += 'a' - 'A';
        return a == b;
    }
    if (a == 0x130 || a == 0x131 || b == 0x130 || b == 0x131) return false;
    pthread_once(&utf8_once, utf8_init);
    if (utf8_locale == (locale_t)0) return false;
    wint_t wa = (wint_t)a, wb = (wint_t)b;
    return towlower_l(wa, utf8_locale) == towlower_l(wb, utf8_locale) ||
           towupper_l(wa, utf8_locale) == towupper_l(wb, utf8_locale);
}

bool tangostd__expression_equal_fold(const char *a, size_t na, const char *b, size_t nb) {
    const unsigned char *s = (const unsigned char *)a, *t = (const unsigned char *)b;
    size_t i = 0, j = 0;
    while (i < na && j < nb) {
        size_t wa, wb;
        uint32_t ra = decode(s + i, na - i, &wa);
        uint32_t rb = decode(t + j, nb - j, &wb);
        if (!rune_fold_eq(ra, rb)) return false;
        i += wa;
        j += wb;
    }
    return i == na && j == nb;
}
