#define _POSIX_C_SOURCE 200809L
#include "expression_internal.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"

static char lower(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c; }
static bool is_digit(char c) { return c >= '0' && c <= '9'; }
static bool is_hex(char c) { return is_digit(c) || (lower(c) >= 'a' && lower(c) <= 'f'); }

/* strconv underscoreOK: '_'는 숫자(또는 진법 접두사) 뒤, 숫자 앞에만 온다 */
static bool underscore_ok(const char *s, size_t n) {
    char saw = '^';
    size_t i = 0;
    if (n >= 1 && (s[0] == '-' || s[0] == '+')) { s++; n--; }
    bool hex = false;
    if (n >= 2 && s[0] == '0' && (lower(s[1]) == 'b' || lower(s[1]) == 'o' || lower(s[1]) == 'x')) {
        i = 2;
        saw = '0';
        hex = lower(s[1]) == 'x';
    }
    for (; i < n; i++) {
        if (is_digit(s[i]) || (hex && lower(s[i]) >= 'a' && lower(s[i]) <= 'f')) { saw = '0'; continue; }
        if (s[i] == '_') {
            if (saw != '0') return false;
            saw = '_';
            continue;
        }
        if (saw == '_') return false;
        saw = '!';
    }
    return saw != '_';
}

/* strconv readFloat의 문법 검사: 문자열 전체가 10진 또는 16진(p 지수 필수) 실수 리터럴이면 true. */
static bool float_syntax_ok(const char *s, size_t n) {
    size_t i = 0;
    bool underscores = false;
    if (i >= n) return false;
    if (s[i] == '+' || s[i] == '-') i++;
    bool hex = false;
    char exp_char = 'e';
    if (i + 2 < n && s[i] == '0' && lower(s[i + 1]) == 'x') {
        hex = true;
        exp_char = 'p';
        i += 2;
    }
    bool sawdot = false, sawdigits = false;
    for (; i < n; i++) {
        char c = s[i];
        if (c == '_') { underscores = true; continue; }
        if (c == '.') {
            if (sawdot) break;
            sawdot = true;
            continue;
        }
        if (is_digit(c) || (hex && is_hex(c))) { sawdigits = true; continue; }
        break;
    }
    if (!sawdigits) return false;
    if (i < n && lower(s[i]) == exp_char) {
        i++;
        if (i >= n) return false;
        if (s[i] == '+' || s[i] == '-') i++;
        if (i >= n || !is_digit(s[i])) return false;
        for (; i < n && (is_digit(s[i]) || s[i] == '_'); i++)
            if (s[i] == '_') underscores = true;
    } else if (hex) {
        return false;
    }
    if (underscores && !underscore_ok(s, i)) return false;
    return i == n;
}

/* strconv.ParseFloat(s, 64)가 오류 없이 유한한 값을 돌려주면 true.
   inf·infinity·nan(대소문자 무시)은 Go에서 읽히지만 무한·NaN이므로 여기서는 모두 false다. */
static bool parse_finite(const char *s, size_t n, double *out) {
    if (memchr(s, '\0', n) || !float_syntax_ok(s, n)) return false;
    char *copy = malloc(n + 1);
    if (!copy) return false;
    size_t k = 0;
    for (size_t i = 0; i < n; i++)
        if (s[i] != '_') copy[k++] = s[i];
    copy[k] = '\0';
    char *end;
    double f = strtod(copy, &end);   /* 밑넘침(ERANGE, 0·비정규 수)은 Go처럼 오류가 아니다 */
    bool ok = *end == '\0' && isfinite(f);
    free(copy);
    if (ok) *out = f;
    return ok;
}

bool tangostd__expression_numbers(const toulmin_value *lhs, const toulmin_value *rhs, double *fv, double *tv) {
    *fv = 0;
    *tv = 0;
    tangostd__buf a = {0}, b = {0};
    tangostd__fmt_v(&a, lhs);
    tangostd__fmt_v(&b, rhs);
    double x = 0, y = 0;
    bool ok = !a.failed && !b.failed &&
              parse_finite(a.data ? a.data : "", a.len, &x) &&
              parse_finite(b.data ? b.data : "", b.len, &y);
    tangostd__buf_free(&a);
    tangostd__buf_free(&b);
    if (!ok) return false;
    *fv = x;
    *tv = y;
    return true;
}
