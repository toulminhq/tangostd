#define _POSIX_C_SOURCE 200809L
#include "internal.h"

#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* ===== encode (encoding/json Marshal) ===== */

/* UTF-8 한 글자 길이와 코드 포인트. 틀린 바이트면 0. */
static size_t utf8_decode(const unsigned char *s, size_t n, unsigned *cp) {
    unsigned c = s[0];
    if (c < 0x80) { *cp = c; return 1; }
    size_t len;
    unsigned min;
    if ((c & 0xE0) == 0xC0) { len = 2; *cp = c & 0x1F; min = 0x80; }
    else if ((c & 0xF0) == 0xE0) { len = 3; *cp = c & 0x0F; min = 0x800; }
    else if ((c & 0xF8) == 0xF0) { len = 4; *cp = c & 0x07; min = 0x10000; }
    else return 0;
    if (len > n) return 0;
    for (size_t i = 1; i < len; i++) {
        if ((s[i] & 0xC0) != 0x80) return 0;
        *cp = (*cp << 6) | (s[i] & 0x3F);
    }
    if (*cp < min || *cp > 0x10FFFF || (*cp >= 0xD800 && *cp <= 0xDFFF)) return 0;
    return len;
}

void tangostd__json_string(tangostd__buf *b, const char *s, size_t n) {
    static const char hex[] = "0123456789abcdef";
    const unsigned char *p = (const unsigned char *)s;
    tangostd__buf_putc(b, '"');
    for (size_t i = 0; i < n;) {
        unsigned c = p[i];
        if (c < 0x80) {
            switch (c) {
            case '"': tangostd__buf_puts(b, "\\\""); break;
            case '\\': tangostd__buf_puts(b, "\\\\"); break;
            case '\n': tangostd__buf_puts(b, "\\n"); break;
            case '\r': tangostd__buf_puts(b, "\\r"); break;
            case '\t': tangostd__buf_puts(b, "\\t"); break;
            case '\b': tangostd__buf_puts(b, "\\b"); break;
            case '\f': tangostd__buf_puts(b, "\\f"); break;
            default:
                if (c < 0x20 || c == '<' || c == '>' || c == '&') {
                    char u[7] = {'\\', 'u', '0', '0', hex[c >> 4], hex[c & 15], 0};
                    tangostd__buf_puts(b, u);
                } else tangostd__buf_putc(b, (char)c);
            }
            i++;
            continue;
        }
        unsigned cp;
        size_t len = utf8_decode(p + i, n - i, &cp);
        if (!len) { tangostd__buf_puts(b, "\\ufffd"); i++; continue; }
        if (cp == 0x2028 || cp == 0x2029) tangostd__buf_printf(b, "\\u%04x", cp);
        else tangostd__buf_putn(b, s + i, len);
        i += len;
    }
    tangostd__buf_putc(b, '"');
}

static int cmp_key(const void *a, const void *b) { return strcmp(*(const char *const *)a, *(const char *const *)b); }

toulmin_error *tangostd__json_encode(tangostd__buf *b, const toulmin_value *v, tangostd__json_ptr_encoder encode_ptr) {
    size_t n = 0;
    switch (toulmin_value_kind_of(v)) {
    case TOULMIN_VALUE_NIL: tangostd__buf_puts(b, "null"); return NULL;
    case TOULMIN_VALUE_BOOL: tangostd__buf_puts(b, toulmin_value_as_bool(v) ? "true" : "false"); return NULL;
    case TOULMIN_VALUE_INT: tangostd__buf_printf(b, "%lld", (long long)toulmin_value_as_int(v)); return NULL;
    case TOULMIN_VALUE_FLOAT: {
        double f = toulmin_value_as_float(v);
        if (isnan(f) || isinf(f)) {
            tangostd__buf tmp = {0};
            tangostd__fmt_float(&tmp, f, 'g');
            toulmin_error *e = toulmin_errorf("json: unsupported value: %s", tmp.data ? tmp.data : "");
            tangostd__buf_free(&tmp);
            return e;
        }
        double a = fabs(f);
        if (a != 0 && (a < 1e-6 || a >= 1e21)) {
            size_t start = b->len;
            tangostd__fmt_float(b, f, 'e');
            /* e-07 → e-7 */
            if (!b->failed && b->len - start >= 4 && b->data[b->len - 4] == 'e' && b->data[b->len - 3] == '-' &&
                b->data[b->len - 2] == '0') {
                b->data[b->len - 2] = b->data[b->len - 1];
                b->len--;
                b->data[b->len] = '\0';
            }
        } else tangostd__fmt_float(b, f, 'f');
        return NULL;
    }
    case TOULMIN_VALUE_STRING: {
        const char *s = toulmin_value_as_string(v, &n);
        tangostd__json_string(b, s, n);
        return NULL;
    }
    case TOULMIN_VALUE_BYTES: {
        const void *p = toulmin_value_as_bytes(v, &n);
        char *s = tangostd__base64_encode(p, n, TANGOSTD__B64_STD);
        if (!s) { b->failed = true; return NULL; }
        tangostd__buf_putc(b, '"');
        tangostd__buf_puts(b, s);
        tangostd__buf_putc(b, '"');
        free(s);
        return NULL;
    }
    case TOULMIN_VALUE_TIME:
        tangostd__buf_putc(b, '"');
        tangostd__fmt_rfc3339nano(b, toulmin_value_as_time(v));
        tangostd__buf_putc(b, '"');
        return NULL;
    case TOULMIN_VALUE_LIST:
        tangostd__buf_putc(b, '[');
        for (size_t i = 0; i < toulmin_value_len(v); i++) {
            if (i) tangostd__buf_putc(b, ',');
            toulmin_error *e = tangostd__json_encode(b, toulmin_value_list_at(v, i), encode_ptr);
            if (e) return e;
        }
        tangostd__buf_putc(b, ']');
        return NULL;
    case TOULMIN_VALUE_MAP: {
        n = toulmin_value_len(v);
        const char **keys = n ? malloc(n * sizeof *keys) : NULL;
        if (n && !keys) { b->failed = true; return NULL; }
        for (size_t i = 0; i < n; i++) keys[i] = toulmin_value_map_key_at(v, i);
        if (n) qsort(keys, n, sizeof *keys, cmp_key);
        tangostd__buf_putc(b, '{');
        for (size_t i = 0; i < n; i++) {
            toulmin_value *e = NULL;
            toulmin_value_map_get(v, keys[i], &e);
            if (i) tangostd__buf_putc(b, ',');
            tangostd__json_string(b, keys[i], strlen(keys[i]));
            tangostd__buf_putc(b, ':');
            toulmin_error *err = tangostd__json_encode(b, e, encode_ptr);
            if (err) { free(keys); return err; }
        }
        tangostd__buf_putc(b, '}');
        free(keys);
        return NULL;
    }
    case TOULMIN_VALUE_REF: {
        const char *const *path = toulmin_value_ref_path(v, &n);
        tangostd__buf_puts(b, "{\"Path\":");
        if (!n) tangostd__buf_puts(b, "null");
        else {
            tangostd__buf_putc(b, '[');
            for (size_t i = 0; i < n; i++) {
                if (i) tangostd__buf_putc(b, ',');
                tangostd__json_string(b, path[i], strlen(path[i]));
            }
            tangostd__buf_putc(b, ']');
        }
        tangostd__buf_putc(b, '}');
        return NULL;
    }
    case TOULMIN_VALUE_ERROR:
        /* Go error 값(내보내지 않은 필드만 가진 구조체)은 {}로 나간다 */
        tangostd__buf_puts(b, "{}");
        return NULL;
    default:
        if (encode_ptr) return encode_ptr(b, v);
        return toulmin_errorf("json: unsupported type: %s", toulmin_value_type_name(v));
    }
}

/* ===== decode (encoding/json Unmarshal into any) ===== */

typedef struct jp { const char *s; size_t n, i; bool plain; } jp;

/* encoding/json quoteChar: 바이트 c를 Go 오류 메시지 꼴('x', '\'', '\n', '\x01', '\x81')로 */
typedef struct qch { char s[16]; } qch;
static qch qc(char ch) {
    qch q;
    unsigned c = (unsigned char)ch;
    const char *esc = NULL;
    switch (c) {
    case '\'': esc = "'\\''"; break;
    case '\\': esc = "'\\\\'"; break;
    case '\a': esc = "'\\a'"; break;
    case '\b': esc = "'\\b'"; break;
    case '\f': esc = "'\\f'"; break;
    case '\n': esc = "'\\n'"; break;
    case '\r': esc = "'\\r'"; break;
    case '\t': esc = "'\\t'"; break;
    case '\v': esc = "'\\v'"; break;
    }
    if (esc) snprintf(q.s, sizeof q.s, "%s", esc);
    else if (c < 0x20 || c >= 0x7f) snprintf(q.s, sizeof q.s, "'\\x%02x'", c);
    else snprintf(q.s, sizeof q.s, "'%c'", (char)c);
    return q;
}

static toulmin_error *jp_err(jp *p) {
    if (p->i >= p->n) return toulmin_errorf("unexpected end of JSON input");
    char c = p->s[p->i];
    return toulmin_errorf("invalid character %s looking for beginning of value", qc(c).s);
}

static void jp_ws(jp *p) {
    while (p->i < p->n && (p->s[p->i] == ' ' || p->s[p->i] == '\t' || p->s[p->i] == '\n' || p->s[p->i] == '\r')) p->i++;
}

static toulmin_error *jp_value(jp *p, toulmin_value **out, int depth);

static int hexv(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static bool read_u4(jp *p, unsigned *u) {
    if (p->i + 4 > p->n) return false;
    *u = 0;
    for (int k = 0; k < 4; k++) {
        int h = hexv(p->s[p->i + (size_t)k]);
        if (h < 0) return false;
        *u = *u * 16 + (unsigned)h;
    }
    p->i += 4;
    return true;
}

static void put_utf8(tangostd__buf *b, unsigned cp) {
    char t[4];
    if (cp < 0x80) { t[0] = (char)cp; tangostd__buf_putn(b, t, 1); }
    else if (cp < 0x800) { t[0] = (char)(0xC0 | cp >> 6); t[1] = (char)(0x80 | (cp & 0x3F)); tangostd__buf_putn(b, t, 2); }
    else if (cp < 0x10000) {
        t[0] = (char)(0xE0 | cp >> 12); t[1] = (char)(0x80 | (cp >> 6 & 0x3F)); t[2] = (char)(0x80 | (cp & 0x3F));
        tangostd__buf_putn(b, t, 3);
    } else {
        t[0] = (char)(0xF0 | cp >> 18); t[1] = (char)(0x80 | (cp >> 12 & 0x3F));
        t[2] = (char)(0x80 | (cp >> 6 & 0x3F)); t[3] = (char)(0x80 | (cp & 0x3F));
        tangostd__buf_putn(b, t, 4);
    }
}

/* p->s[p->i] == '"' */
static toulmin_error *jp_string(jp *p, tangostd__buf *b) {
    p->i++;
    while (p->i < p->n) {
        unsigned char c = (unsigned char)p->s[p->i];
        if (c == '"') { p->i++; if (!b->data) tangostd__buf_putn(b, "", 0); return NULL; }
        if (c < 0x20) return toulmin_errorf("invalid character %s in string", qc((char)c).s);
        if (c == '\\') {
            p->i++;
            if (p->i >= p->n) break;
            char e = p->s[p->i++];
            switch (e) {
            case '"': case '\\': case '/': tangostd__buf_putc(b, e); break;
            case 'b': tangostd__buf_putc(b, '\b'); break;
            case 'f': tangostd__buf_putc(b, '\f'); break;
            case 'n': tangostd__buf_putc(b, '\n'); break;
            case 'r': tangostd__buf_putc(b, '\r'); break;
            case 't': tangostd__buf_putc(b, '\t'); break;
            case 'u': {
                unsigned u;
                if (!read_u4(p, &u)) return toulmin_errorf("invalid character in \\u hexadecimal character escape");
                if (u >= 0xD800 && u < 0xDC00) {
                    unsigned lo;
                    size_t save = p->i;
                    if (p->i + 1 < p->n && p->s[p->i] == '\\' && p->s[p->i + 1] == 'u') {
                        p->i += 2;
                        if (read_u4(p, &lo) && lo >= 0xDC00 && lo < 0xE000) {
                            put_utf8(b, 0x10000 + ((u - 0xD800) << 10) + (lo - 0xDC00));
                            break;
                        }
                    }
                    p->i = save;
                    u = 0xFFFD;
                } else if (u >= 0xDC00 && u < 0xE000) u = 0xFFFD;
                put_utf8(b, u);
                break;
            }
            default: return toulmin_errorf("invalid character %s in string escape code", qc(e).s);
            }
            continue;
        }
        unsigned cp;
        size_t len = utf8_decode((const unsigned char *)p->s + p->i, p->n - p->i, &cp);
        if (!len) { put_utf8(b, 0xFFFD); p->i++; continue; }
        tangostd__buf_putn(b, p->s + p->i, len);
        p->i += len;
    }
    return toulmin_errorf("unexpected end of JSON input");
}

static toulmin_error *jp_number(jp *p, toulmin_value **out) {
    size_t st = p->i;
    bool is_int = true;
    if (p->s[p->i] == '-') p->i++;
    if (p->i >= p->n) return toulmin_errorf("unexpected end of JSON input");
    if (p->s[p->i] == '0') p->i++;
    else if (p->s[p->i] >= '1' && p->s[p->i] <= '9') while (p->i < p->n && p->s[p->i] >= '0' && p->s[p->i] <= '9') p->i++;
    else return toulmin_errorf("invalid character %s in numeric literal", qc(p->s[p->i]).s);
    if (p->i < p->n && p->s[p->i] == '.') {
        is_int = false;
        p->i++;
        if (p->i >= p->n) return toulmin_errorf("unexpected end of JSON input");
        if (p->s[p->i] < '0' || p->s[p->i] > '9') return toulmin_errorf("invalid character %s after decimal point in numeric literal", qc(p->s[p->i]).s);
        while (p->i < p->n && p->s[p->i] >= '0' && p->s[p->i] <= '9') p->i++;
    }
    if (p->i < p->n && (p->s[p->i] == 'e' || p->s[p->i] == 'E')) {
        is_int = false;
        p->i++;
        if (p->i < p->n && (p->s[p->i] == '+' || p->s[p->i] == '-')) p->i++;
        if (p->i >= p->n) return toulmin_errorf("unexpected end of JSON input");
        if (p->s[p->i] < '0' || p->s[p->i] > '9') return toulmin_errorf("invalid character %s in exponent of numeric literal", qc(p->s[p->i]).s);
        while (p->i < p->n && p->s[p->i] >= '0' && p->s[p->i] <= '9') p->i++;
    }
    char tmp[512];
    size_t len = p->i - st;
    if (len >= sizeof tmp) len = sizeof tmp - 1;
    memcpy(tmp, p->s + st, len);
    tmp[len] = '\0';
    if (p->plain && is_int) {
        errno = 0;
        long long ll = strtoll(tmp, NULL, 10);
        if (errno == 0) { *out = toulmin_value_int(ll); return *out ? NULL : toulmin_errorf("out of memory"); }
    }
    *out = toulmin_value_float(strtod(tmp, NULL));
    return *out ? NULL : toulmin_errorf("out of memory");
}

static toulmin_error *jp_lit(jp *p, const char *lit, toulmin_value *v, toulmin_value **out) {
    size_t n = strlen(lit);
    for (size_t k = 0; k < n; k++) {
        if (p->i + k >= p->n) { toulmin_value_release(v); return toulmin_errorf("unexpected end of JSON input"); }
        if (p->s[p->i + k] != lit[k]) {
            toulmin_value_release(v);
            return toulmin_errorf("invalid character %s in literal %s (expecting '%c')", qc(p->s[p->i + k]).s, lit, lit[k]);
        }
    }
    p->i += n;
    *out = v;
    return NULL;
}

static toulmin_error *jp_value(jp *p, toulmin_value **out, int depth) {
    *out = NULL;
    if (depth > 10000) return toulmin_errorf("exceeded max depth");
    jp_ws(p);
    if (p->i >= p->n) return jp_err(p);
    char c = p->s[p->i];
    if (c == '{') {
        p->i++;
        toulmin_value *m = toulmin_value_map();
        if (!m) return toulmin_errorf("out of memory");
        jp_ws(p);
        if (p->i < p->n && p->s[p->i] == '}') { p->i++; *out = m; return NULL; }
        for (;;) {
            jp_ws(p);
            if (p->i >= p->n) { toulmin_value_release(m); return toulmin_errorf("unexpected end of JSON input"); }
            if (p->s[p->i] != '"') {
                toulmin_value_release(m);
                return toulmin_errorf("invalid character %s looking for beginning of object key string", qc(p->s[p->i]).s);
            }
            tangostd__buf key = {0};
            toulmin_error *e = jp_string(p, &key);
            if (e) { tangostd__buf_free(&key); toulmin_value_release(m); return e; }
            jp_ws(p);
            if (p->i >= p->n || p->s[p->i] != ':') {
                tangostd__buf_free(&key);
                toulmin_value_release(m);
                if (p->i >= p->n) return toulmin_errorf("unexpected end of JSON input");
                return toulmin_errorf("invalid character %s after object key", qc(p->s[p->i]).s);
            }
            p->i++;
            toulmin_value *v = NULL;
            e = jp_value(p, &v, depth + 1);
            if (e) { tangostd__buf_free(&key); toulmin_value_release(m); return e; }
            toulmin_value_map_set(m, key.data ? key.data : "", v);
            tangostd__buf_free(&key);
            jp_ws(p);
            if (p->i >= p->n) { toulmin_value_release(m); return toulmin_errorf("unexpected end of JSON input"); }
            if (p->s[p->i] == ',') { p->i++; continue; }
            if (p->s[p->i] == '}') { p->i++; *out = m; return NULL; }
            toulmin_value_release(m);
            return toulmin_errorf("invalid character %s after object key:value pair", qc(p->s[p->i]).s);
        }
    }
    if (c == '[') {
        p->i++;
        toulmin_value *l = toulmin_value_list();
        if (!l) return toulmin_errorf("out of memory");
        jp_ws(p);
        if (p->i < p->n && p->s[p->i] == ']') { p->i++; *out = l; return NULL; }
        for (;;) {
            toulmin_value *v = NULL;
            toulmin_error *e = jp_value(p, &v, depth + 1);
            if (e) { toulmin_value_release(l); return e; }
            toulmin_value_list_append(l, v);
            jp_ws(p);
            if (p->i >= p->n) { toulmin_value_release(l); return toulmin_errorf("unexpected end of JSON input"); }
            if (p->s[p->i] == ',') { p->i++; continue; }
            if (p->s[p->i] == ']') { p->i++; *out = l; return NULL; }
            toulmin_value_release(l);
            return toulmin_errorf("invalid character %s after array element", qc(p->s[p->i]).s);
        }
    }
    if (c == '"') {
        tangostd__buf b = {0};
        toulmin_error *e = jp_string(p, &b);
        if (e) { tangostd__buf_free(&b); return e; }
        *out = toulmin_value_string_n(b.data ? b.data : "", b.len);
        tangostd__buf_free(&b);
        return *out ? NULL : toulmin_errorf("out of memory");
    }
    if (c == '-' || (c >= '0' && c <= '9')) return jp_number(p, out);
    if (c == 't') return jp_lit(p, "true", toulmin_value_bool(true), out);
    if (c == 'f') return jp_lit(p, "false", toulmin_value_bool(false), out);
    if (c == 'n') return jp_lit(p, "null", NULL, out);
    return jp_err(p);
}

toulmin_error *tangostd__json_decode(const char *s, size_t n, bool plain_numbers, toulmin_value **out) {
    jp p = {s, n, 0, plain_numbers};
    *out = NULL;
    toulmin_value *v = NULL;
    toulmin_error *e = jp_value(&p, &v, 0);
    if (e) return e;
    jp_ws(&p);
    if (p.i < p.n) {
        toulmin_value_release(v);
        return toulmin_errorf("invalid character %s after top-level value", qc(p.s[p.i]).s);
    }
    *out = v;
    return NULL;
}
