#define _POSIX_C_SOURCE 200809L
#include "response_internal.h"

#include <stdlib.h>
#include <string.h>

/* Value 소유·복사·저장(From, setKind, addCookie, http.Header.Add). */

static char *dup_or_empty(const char *s) { return strdup(s ? s : ""); }

void tangostd__response_cookie_clear(tangostd_response_http_cookie *c) {
    if (!c) return;
    free(c->name);
    free(c->value);
    free(c->path);
    free(c->domain);
    memset(c, 0, sizeof *c);
}

void tangostd__response_file_data_clear(tangostd_response_file_data *f) {
    if (!f) return;
    free(f->path);
    free(f->content);
    free(f->filename);
    free(f->content_type);
    free(f->disposition);
    memset(f, 0, sizeof *f);
}

static void header_clear(tangostd_response_http_header *h) {
    free(h->name);
    for (size_t i = 0; i < h->n_values; i++) free(h->values[i]);
    free(h->values);
    memset(h, 0, sizeof *h);
}

void tangostd_response_value_clear(tangostd_response_value *v) {
    if (!v) return;
    toulmin_value_release(v->body);
    free(v->location);
    tangostd__response_file_data_clear(&v->file);
    for (size_t i = 0; i < v->n_headers; i++) header_clear(&v->headers[i]);
    free(v->headers);
    for (size_t i = 0; i < v->n_cookies; i++) tangostd__response_cookie_clear(&v->cookies[i]);
    free(v->cookies);
    memset(v, 0, sizeof *v);
}

static bool cookie_copy(tangostd_response_http_cookie *dst, const tangostd_response_http_cookie *src) {
    *dst = *src;
    dst->name = dup_or_empty(src->name);
    dst->value = dup_or_empty(src->value);
    dst->path = dup_or_empty(src->path);
    dst->domain = dup_or_empty(src->domain);
    if (dst->name && dst->value && dst->path && dst->domain) return true;
    tangostd__response_cookie_clear(dst);
    return false;
}

static bool header_copy(tangostd_response_http_header *dst, const tangostd_response_http_header *src) {
    memset(dst, 0, sizeof *dst);
    dst->name = dup_or_empty(src->name);
    dst->values = calloc(src->n_values ? src->n_values : 1, sizeof *dst->values);
    if (!dst->name || !dst->values) { header_clear(dst); return false; }
    for (; dst->n_values < src->n_values; dst->n_values++) {
        dst->values[dst->n_values] = dup_or_empty(src->values[dst->n_values]);
        if (!dst->values[dst->n_values]) { header_clear(dst); return false; }
    }
    return true;
}

static bool file_copy(tangostd_response_file_data *dst, const tangostd_response_file_data *src) {
    memset(dst, 0, sizeof *dst);
    bool ok = true;
    if (src->path) ok = ok && (dst->path = strdup(src->path)) != NULL;
    if (src->filename) ok = ok && (dst->filename = strdup(src->filename)) != NULL;
    if (src->content_type) ok = ok && (dst->content_type = strdup(src->content_type)) != NULL;
    if (src->disposition) ok = ok && (dst->disposition = strdup(src->disposition)) != NULL;
    if (ok && src->content) {
        dst->content = malloc(src->content_len + 1);
        if (dst->content) {
            memcpy(dst->content, src->content, src->content_len);
            dst->content[src->content_len] = '\0';
            dst->content_len = src->content_len;
        } else {
            ok = false;
        }
    }
    if (!ok) tangostd__response_file_data_clear(dst);
    return ok;
}

/* Go의 Value 값 복사(헤더·쿠키 슬라이스까지 깊이). */
static bool value_copy(tangostd_response_value *dst, const tangostd_response_value *src) {
    memset(dst, 0, sizeof *dst);
    dst->kind = src->kind;
    dst->status = src->status;
    dst->body = toulmin_value_retain(src->body);
    if (src->location && !(dst->location = strdup(src->location))) goto fail;
    if (!file_copy(&dst->file, &src->file)) goto fail;
    if (src->n_headers) {
        dst->headers = calloc(src->n_headers, sizeof *dst->headers);
        if (!dst->headers) goto fail;
        for (; dst->n_headers < src->n_headers; dst->n_headers++)
            if (!header_copy(&dst->headers[dst->n_headers], &src->headers[dst->n_headers])) goto fail;
    }
    if (src->n_cookies) {
        dst->cookies = calloc(src->n_cookies, sizeof *dst->cookies);
        if (!dst->cookies) goto fail;
        for (; dst->n_cookies < src->n_cookies; dst->n_cookies++)
            if (!cookie_copy(&dst->cookies[dst->n_cookies], &src->cookies[dst->n_cookies])) goto fail;
    }
    return true;
fail:
    tangostd_response_value_clear(dst);
    return false;
}

bool tangostd_response_from(toulmin_context *ctx, tangostd_response_value *out) {
    memset(out, 0, sizeof *out);
    toulmin_value *v = ctx ? ctx->get(ctx, TANGOSTD_RESPONSE_CTX_KEY) : NULL;
    const char *t = toulmin_value_ptr_type(v);
    if (!t || strcmp(t, TANGOSTD_RESPONSE_VALUE_TYPE) != 0) return false;
    const tangostd_response_value *cur = toulmin_value_ptr_data(v);
    return cur && value_copy(out, cur);
}

static void value_dtor(void *p) {
    tangostd_response_value_clear(p);
    free(p);
}

toulmin_error *tangostd__response_store(toulmin_context *ctx, tangostd_response_value *v) {
    tangostd_response_value *heap = malloc(sizeof *heap);
    if (!heap) {
        tangostd_response_value_clear(v);
        return toulmin_errorf("out of memory");
    }
    *heap = *v;
    memset(v, 0, sizeof *v);
    toulmin_value *pv = toulmin_value_ptr(TANGOSTD_RESPONSE_VALUE_TYPE, heap, value_dtor);
    if (!pv) {
        value_dtor(heap);
        return toulmin_errorf("out of memory");
    }
    ctx->set(ctx, TANGOSTD_RESPONSE_CTX_KEY, pv);
    return NULL;
}

toulmin_error *tangostd__response_set_kind(toulmin_context *ctx, tangostd_response_value *next) {
    tangostd_response_value cur;
    tangostd_response_from(ctx, &cur);
    /* next의 이전 headers·cookies 자리는 cur의 것으로 바꾼다 */
    tangostd_response_value old = {0};
    old.headers = next->headers;
    old.n_headers = next->n_headers;
    old.cookies = next->cookies;
    old.n_cookies = next->n_cookies;
    tangostd_response_value_clear(&old);
    next->headers = cur.headers;
    next->n_headers = cur.n_headers;
    next->cookies = cur.cookies;
    next->n_cookies = cur.n_cookies;
    cur.headers = NULL;
    cur.n_headers = 0;
    cur.cookies = NULL;
    cur.n_cookies = 0;
    tangostd_response_value_clear(&cur);
    return tangostd__response_store(ctx, next);
}

toulmin_error *tangostd__response_add_cookie(toulmin_context *ctx, tangostd_response_http_cookie *c) {
    tangostd_response_value cur;
    tangostd_response_from(ctx, &cur);
    tangostd_response_http_cookie *grown = realloc(cur.cookies, (cur.n_cookies + 1) * sizeof *grown);
    if (!grown) {
        tangostd__response_cookie_clear(c);
        tangostd_response_value_clear(&cur);
        return toulmin_errorf("out of memory");
    }
    cur.cookies = grown;
    cur.cookies[cur.n_cookies++] = *c;
    memset(c, 0, sizeof *c);
    return tangostd__response_store(ctx, &cur);
}

/* validHeaderFieldByte: RFC 7230 token 글자 */
static bool valid_header_field_byte(unsigned char c) {
    if (c >= 0x80) return false;
    if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) return true;
    return c != '\0' && strchr("!#$%&'*+-.^_`|~", c) != NULL;
}

char *tangostd__response_canonical_header_key(const char *s) {
    char *out = strdup(s ? s : "");
    if (!out) return NULL;
    for (size_t i = 0; out[i]; i++)
        if (!valid_header_field_byte((unsigned char)out[i])) return out; /* 공백·잘못된 글자: 그대로 */
    bool upper = true;
    for (size_t i = 0; out[i]; i++) {
        char c = out[i];
        if (upper && c >= 'a' && c <= 'z') c = (char)(c - ('a' - 'A'));
        else if (!upper && c >= 'A' && c <= 'Z') c = (char)(c + ('a' - 'A'));
        out[i] = c;
        upper = c == '-';
    }
    return out;
}

toulmin_error *tangostd__response_header_add(tangostd_response_value *v, const char *name, const char *value) {
    char *key = tangostd__response_canonical_header_key(name);
    char *val = dup_or_empty(value);
    if (!key || !val) goto oom;
    tangostd_response_http_header *h = NULL;
    for (size_t i = 0; i < v->n_headers; i++)
        if (strcmp(v->headers[i].name, key) == 0) { h = &v->headers[i]; break; }
    if (!h) {
        tangostd_response_http_header *g = realloc(v->headers, (v->n_headers + 1) * sizeof *g);
        if (!g) goto oom;
        v->headers = g;
        h = &v->headers[v->n_headers++];
        memset(h, 0, sizeof *h);
        h->name = key;
        key = NULL;
    }
    char **vs = realloc(h->values, (h->n_values + 1) * sizeof *vs);
    if (!vs) goto oom;
    h->values = vs;
    h->values[h->n_values++] = val;
    free(key);
    return NULL;
oom:
    free(key);
    free(val);
    return toulmin_errorf("out of memory");
}
