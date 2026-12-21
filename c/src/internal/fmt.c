#define _POSIX_C_SOURCE 200809L
#include "internal.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* --- strconv 최단 자릿수: 값 = 0.d1d2…dn × 10^dp --- */
static int shortest_digits(double f, char digits[32], int *dp) {
    char tmp[64];
    for (int p = 1; p <= 17; p++) {
        snprintf(tmp, sizeof tmp, "%.*e", p - 1, f);
        if (strtod(tmp, NULL) == f || p == 17) break;
    }
    /* tmp: [-]d[.ddd]e±XX */
    const char *s = tmp;
    if (*s == '-') s++;
    int n = 0;
    for (; *s && *s != 'e'; s++)
        if (*s >= '0' && *s <= '9') digits[n++] = *s;
    int e = atoi(s + 1);
    while (n > 1 && digits[n - 1] == '0') n--;
    digits[n] = '\0';
    *dp = e + 1;
    return n;
}

static void put_e(tangstd__buf *b, const char *d, int nd, int dp) {
    tangstd__buf_putc(b, d[0]);
    if (nd > 1) { tangstd__buf_putc(b, '.'); tangstd__buf_putn(b, d + 1, (size_t)nd - 1); }
    int e = dp - 1;
    tangstd__buf_printf(b, "e%c%02d", e < 0 ? '-' : '+', e < 0 ? -e : e);
}

static void put_f(tangstd__buf *b, const char *d, int nd, int dp) {
    if (dp <= 0) {
        tangstd__buf_putc(b, '0');
        tangstd__buf_putc(b, '.');
        for (int i = 0; i < -dp; i++) tangstd__buf_putc(b, '0');
        tangstd__buf_putn(b, d, (size_t)nd);
        return;
    }
    for (int i = 0; i < dp; i++) tangstd__buf_putc(b, i < nd ? d[i] : '0');
    if (nd > dp) { tangstd__buf_putc(b, '.'); tangstd__buf_putn(b, d + dp, (size_t)(nd - dp)); }
}

void tangstd__fmt_float(tangstd__buf *b, double f, char fmt) {
    if (isnan(f)) { tangstd__buf_puts(b, "NaN"); return; }
    if (isinf(f)) { tangstd__buf_puts(b, f > 0 ? "+Inf" : "-Inf"); return; }
    if (signbit(f)) { tangstd__buf_putc(b, '-'); f = -f; }
    if (f == 0) { tangstd__buf_putc(b, '0'); return; }
    char d[32];
    int dp;
    int nd = shortest_digits(f, d, &dp);
    if (fmt == 'e') { put_e(b, d, nd, dp); return; }
    if (fmt == 'f') { put_f(b, d, nd, dp); return; }
    /* 'g' 최단: strconv는 최단일 때 정밀도 6으로 %e 여부를 정한다 */
    int exp = dp - 1;
    if (exp < -4 || exp >= 6) put_e(b, d, nd, dp);
    else put_f(b, d, nd, dp);
}

/* --- 날짜 계산(UTC) --- */
static int64_t days_from_civil(int64_t y, unsigned m, unsigned d) {
    y -= m <= 2;
    int64_t era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (int64_t)doe - 719468;
}

static void civil_from_days(int64_t z, int64_t *y, unsigned *m, unsigned *d) {
    z += 719468;
    int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = (unsigned)(z - era * 146097);
    unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    unsigned mp = (5 * doy + 2) / 153;
    *d = doy - (153 * mp + 2) / 5 + 1;
    *m = mp < 10 ? mp + 3 : mp - 9;
    *y = (int64_t)yoe + era * 400 + (*m <= 2);
}

static void split_time(int64_t ns, int64_t *y, unsigned *mo, unsigned *d, int *h, int *mi, int *s, int64_t *frac) {
    int64_t sec = ns / 1000000000, f = ns % 1000000000;
    if (f < 0) { f += 1000000000; sec--; }
    int64_t days = sec / 86400, rem = sec % 86400;
    if (rem < 0) { rem += 86400; days--; }
    civil_from_days(days, y, mo, d);
    *h = (int)(rem / 3600);
    *mi = (int)(rem % 3600 / 60);
    *s = (int)(rem % 60);
    *frac = f;
}

static void put_frac(tangstd__buf *b, int64_t frac) {
    if (!frac) return;
    char t[16];
    snprintf(t, sizeof t, "%09lld", (long long)frac);
    int n = 9;
    while (n > 0 && t[n - 1] == '0') n--;
    tangstd__buf_putc(b, '.');
    tangstd__buf_putn(b, t, (size_t)n);
}

static void fmt_time(tangstd__buf *b, int64_t ns, bool rfc) {
    int64_t y, frac;
    unsigned mo, d;
    int h, mi, s;
    split_time(ns, &y, &mo, &d, &h, &mi, &s, &frac);
    tangstd__buf_printf(b, "%04lld-%02u-%02u%c%02d:%02d:%02d", (long long)y, mo, d, rfc ? 'T' : ' ', h, mi, s);
    put_frac(b, frac);
    tangstd__buf_puts(b, rfc ? "Z" : " +0000 UTC");
}

void tangstd__fmt_rfc3339nano(tangstd__buf *b, int64_t unix_nano) { fmt_time(b, unix_nano, true); }

static int digits_n(const char **p, int n) {
    int v = 0;
    for (int i = 0; i < n; i++) {
        if ((*p)[i] < '0' || (*p)[i] > '9') return -1;
        v = v * 10 + ((*p)[i] - '0');
    }
    *p += n;
    return v;
}

bool tangstd__parse_rfc3339(const char *s, int64_t *out) {
    const char *p = s;
    int y = digits_n(&p, 4);
    if (y < 0 || *p++ != '-') return false;
    int mo = digits_n(&p, 2);
    if (mo < 1 || mo > 12 || *p++ != '-') return false;
    int d = digits_n(&p, 2);
    if (d < 1 || d > 31 || (*p != 'T' && *p != 't')) return false;
    p++;
    int h = digits_n(&p, 2);
    if (h < 0 || h > 23 || *p++ != ':') return false;
    int mi = digits_n(&p, 2);
    if (mi < 0 || mi > 59 || *p++ != ':') return false;
    int sec = digits_n(&p, 2);
    if (sec < 0 || sec > 59) return false;
    int64_t frac = 0;
    if (*p == '.') {
        p++;
        int n = 0;
        while (*p >= '0' && *p <= '9') {
            if (n < 9) frac = frac * 10 + (*p - '0');
            n++;
            p++;
        }
        if (!n) return false;
        for (; n < 9; n++) frac *= 10;
    }
    int64_t off = 0;
    if (*p == 'Z' || *p == 'z') p++;
    else if (*p == '+' || *p == '-') {
        int sign = *p++ == '-' ? -1 : 1;
        int oh = digits_n(&p, 2);
        if (oh < 0 || *p++ != ':') return false;
        int om = digits_n(&p, 2);
        if (om < 0) return false;
        off = sign * (oh * 3600 + om * 60);
    } else return false;
    if (*p) return false;
    int64_t days = days_from_civil(y, (unsigned)mo, (unsigned)d);
    *out = ((days * 86400 + h * 3600 + mi * 60 + sec) - off) * 1000000000 + frac;
    return true;
}

int64_t (*tangstd__now_hook)(void) = NULL;

int64_t tangstd__now(void) {
    if (tangstd__now_hook) return tangstd__now_hook();
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (int64_t)ts.tv_sec * 1000000000 + ts.tv_nsec;
}

/* --- Go %v --- */
static int cmp_key(const void *a, const void *b) { return strcmp(*(const char *const *)a, *(const char *const *)b); }

void tangstd__fmt_v(tangstd__buf *b, const tangine_value *v) {
    size_t n = 0;
    switch (tangine_value_kind_of(v)) {
    case TANGINE_VALUE_NIL: tangstd__buf_puts(b, "<nil>"); break;
    case TANGINE_VALUE_BOOL: tangstd__buf_puts(b, tangine_value_as_bool(v) ? "true" : "false"); break;
    case TANGINE_VALUE_INT: tangstd__buf_printf(b, "%lld", (long long)tangine_value_as_int(v)); break;
    case TANGINE_VALUE_FLOAT: tangstd__fmt_float(b, tangine_value_as_float(v), 'g'); break;
    case TANGINE_VALUE_STRING: {
        const char *s = tangine_value_as_string(v, &n);
        tangstd__buf_putn(b, s, n);
        break;
    }
    case TANGINE_VALUE_BYTES: {
        const unsigned char *p = tangine_value_as_bytes(v, &n);
        tangstd__buf_putc(b, '[');
        for (size_t i = 0; i < n; i++) tangstd__buf_printf(b, i ? " %u" : "%u", p[i]);
        tangstd__buf_putc(b, ']');
        break;
    }
    case TANGINE_VALUE_TIME: fmt_time(b, tangine_value_as_time(v), false); break;
    case TANGINE_VALUE_LIST:
        tangstd__buf_putc(b, '[');
        for (size_t i = 0; i < tangine_value_len(v); i++) {
            if (i) tangstd__buf_putc(b, ' ');
            tangstd__fmt_v(b, tangine_value_list_at(v, i));
        }
        tangstd__buf_putc(b, ']');
        break;
    case TANGINE_VALUE_MAP: {
        n = tangine_value_len(v);
        const char **keys = n ? malloc(n * sizeof *keys) : NULL;
        if (n && !keys) { b->failed = true; break; }
        for (size_t i = 0; i < n; i++) keys[i] = tangine_value_map_key_at(v, i);
        if (n) qsort(keys, n, sizeof *keys, cmp_key);
        tangstd__buf_puts(b, "map[");
        for (size_t i = 0; i < n; i++) {
            tangine_value *e = NULL;
            tangine_value_map_get(v, keys[i], &e);
            if (i) tangstd__buf_putc(b, ' ');
            tangstd__buf_puts(b, keys[i]);
            tangstd__buf_putc(b, ':');
            tangstd__fmt_v(b, e);
        }
        tangstd__buf_putc(b, ']');
        free(keys);
        break;
    }
    case TANGINE_VALUE_REF: {
        const char *const *path = tangine_value_ref_path(v, &n);
        tangstd__buf_puts(b, "{[");
        for (size_t i = 0; i < n; i++) {
            if (i) tangstd__buf_putc(b, ' ');
            tangstd__buf_puts(b, path[i]);
        }
        tangstd__buf_puts(b, "]}");
        break;
    }
    case TANGINE_VALUE_ERROR: tangstd__buf_puts(b, tangine_error_message(tangine_value_as_error(v))); break;
    default:
        /* 그 밖의 Go 형(PTR): 구조체 내용을 알 수 없으므로 "&<형 태그>"로 쓴다 */
        tangstd__buf_putc(b, '&');
        tangstd__buf_puts(b, tangine_value_type_name(v));
        break;
    }
}

char *tangstd__sprint_v(const tangine_value *v) {
    tangstd__buf b = {0};
    tangstd__fmt_v(&b, v);
    return tangstd__buf_take(&b);
}
