#define _POSIX_C_SOURCE 200809L
#include "response_internal.h"
#include "../internal/internal.h"

#include <stdlib.h>
#include <string.h>

/* do 함수(JSON, JSONStatus, NoContent, Redirect, File, Cookie, ClearCookie, Header)와 readCookie·readFileData. */

tangine_error *tangstd_response_json(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                      void *user_data) {
    (void)user_data;
    tangine_value *body = tangine_value_map();
    if (!body) return tangine_errorf("out of memory");
    for (size_t i = 0; i < n_specs; i++) {
        const char *name = tangine_in_spec_name(specs[i]);
        if (!name) continue;
        tangine_value *v = NULL;
        tangine_specs_get(ctx, specs, n_specs, name, &v);
        if (!v) v = tangine_value_nil();
        if (tangine_value_map_set(body, name, v) != TANGINE_OK) {
            tangine_value_release(body);
            return tangine_errorf("out of memory");
        }
    }
    tangstd_response_value next = {0};
    next.kind = TANGSTD_RESPONSE_KIND_JSON;
    next.body = body;
    return tangstd__response_set_kind(ctx, &next);
}

tangine_error *tangstd_response_json_status(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                             void *user_data) {
    (void)user_data;
    int64_t status = 0;
    tangine_error *e = tangstd__arg_int(ctx, specs, n_specs, "status", &status);
    if (e) return e;
    if (status < 100 || status > 599)
        return tangine_errorf("response: JSONStatus: status %lld is not an HTTP status", (long long)status);
    tangine_value *body = NULL;
    e = tangine_opt_arg(ctx, specs, n_specs, "body", TANGINE_VALUE_MAP, &body);
    if (e) return e;
    if (!body && !(body = tangine_value_map())) return tangine_errorf("out of memory");
    tangstd_response_value next = {0};
    next.kind = TANGSTD_RESPONSE_KIND_JSON;
    next.status = (int)status;
    next.body = body;
    return tangstd__response_set_kind(ctx, &next);
}

tangine_error *tangstd_response_no_content(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                            void *user_data) {
    (void)specs;
    (void)n_specs;
    (void)user_data;
    tangstd_response_value next = {0};
    next.kind = TANGSTD_RESPONSE_KIND_NO_CONTENT;
    next.status = 204;
    return tangstd__response_set_kind(ctx, &next);
}

tangine_error *tangstd_response_redirect(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                          void *user_data) {
    (void)user_data;
    char *location = NULL;
    tangine_error *e = tangstd__arg_string(ctx, specs, n_specs, "location", &location);
    if (e) return e;
    if (location[0] == '\0') {
        free(location);
        return tangine_errorf("response: Redirect: location is empty");
    }
    int64_t status = 0;
    e = tangstd__opt_int(ctx, specs, n_specs, "status", &status);
    if (e) { free(location); return e; }
    if (status == 0) status = 302;
    if (!tangstd__response_is_redirect_status(status)) {
        free(location);
        return tangine_errorf("response: Redirect: status %lld is not 301, 302, 303, 307 or 308", (long long)status);
    }
    tangstd_response_value next = {0};
    next.kind = TANGSTD_RESPONSE_KIND_REDIRECT;
    next.status = (int)status;
    next.location = location;
    return tangstd__response_set_kind(ctx, &next);
}

/* filepath.Base (유닉스) */
static char *path_base(const char *p) {
    size_t n = strlen(p);
    if (n == 0) return strdup(".");
    while (n > 0 && p[n - 1] == '/') n--;
    if (n == 0) return strdup("/");
    size_t i = n;
    while (i > 0 && p[i - 1] != '/') i--;
    return strndup(p + i, n - i);
}

tangine_error *tangstd__response_read_file_data(tangine_context *ctx, tangine_spec *const *specs, size_t n,
                                                 tangstd_response_file_data *out) {
    memset(out, 0, sizeof *out);
    static const char *const names[] = {"path", "content", "filename", "content-type", "disposition"};
    char *s[5];
    tangine_error *e = tangstd__response_opt_strings(ctx, specs, n, names, 5, s);
    if (e) return e;
    tangine_value *cv = NULL;
    bool has_content = tangine_specs_get(ctx, specs, n, "content", &cv);
    tangine_value_release(cv);
    tangstd_response_file_data f = {0};
    f.path = s[0];
    f.filename = s[2];
    f.content_type = s[3];
    f.disposition = s[4];
    char *content = s[1];
    if ((f.path[0] == '\0') == !has_content) {
        e = tangine_errorf("response: File: give exactly one of path and content");
        goto fail;
    }
    if (tangstd__response_has_dot_dot(f.path)) {
        char *q = tangstd__response_quote(f.path);
        e = tangine_errorf("response: File: path %s has a \"..\" element", q ? q : f.path);
        free(q);
        goto fail;
    }
    if (has_content) {
        f.content_len = strlen(content);
        f.content = (unsigned char *)content;
        content = NULL;
    } else if (f.filename[0] == '\0') {
        char *b = path_base(f.path);
        if (!b) { e = tangine_errorf("out of memory"); goto fail; }
        free(f.filename);
        f.filename = b;
    }
    if (f.content_type[0] == '\0') {
        free(f.content_type);
        if (!(f.content_type = strdup(tangstd__response_content_type_of(f.filename)))) {
            e = tangine_errorf("out of memory");
            goto fail;
        }
    }
    if (f.disposition[0] == '\0') {
        free(f.disposition);
        if (!(f.disposition = strdup("attachment"))) { e = tangine_errorf("out of memory"); goto fail; }
    }
    if (strcmp(f.disposition, "attachment") != 0 && strcmp(f.disposition, "inline") != 0) {
        char *q = tangstd__response_quote(f.disposition);
        e = tangine_errorf("response: File: disposition %s is not attachment or inline", q ? q : f.disposition);
        free(q);
        goto fail;
    }
    free(content);
    *out = f;
    return NULL;
fail:
    free(content);
    tangstd__response_file_data_clear(&f);
    return e;
}

tangine_error *tangstd_response_file(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                      void *user_data) {
    (void)user_data;
    tangstd_response_value next = {0};
    tangine_error *e = tangstd__response_read_file_data(ctx, specs, n_specs, &next.file);
    if (e) return e;
    next.kind = TANGSTD_RESPONSE_KIND_FILE;
    return tangstd__response_set_kind(ctx, &next);
}

static tangine_error *cookie_scope(tangine_context *ctx, tangine_spec *const *specs, size_t n,
                                   const char *op, char **name, char **s, size_t count) {
    static const char *const names[] = {"path", "domain", "value", "same-site"};
    tangine_error *e = tangstd__arg_string(ctx, specs, n, "name", name);
    if (e) return e;
    if (!**name) {
        free(*name);
        return tangine_errorf("response: %s: name is empty", op);
    }
    e = tangstd__response_opt_strings(ctx, specs, n, names, count, s);
    if (e) { free(*name); return e; }
    if (!*s[0]) {
        free(s[0]);
        if (!(s[0] = strdup("/"))) {
            free(*name);
            for (size_t i = 1; i < count; i++) free(s[i]);
            return tangine_errorf("out of memory");
        }
    }
    return NULL;
}

tangine_error *tangstd__response_read_cookie(tangine_context *ctx, tangine_spec *const *specs, size_t n,
                                              tangstd_response_http_cookie *out) {
    memset(out, 0, sizeof *out);
    char *name = NULL, *s[4];
    tangine_error *e = cookie_scope(ctx, specs, n, "Cookie", &name, s, 4);
    if (e) return e;
    int64_t max_age = 0;
    bool secure = false, http_only = false;
    int same_site = 0;
    if ((e = tangstd__opt_int(ctx, specs, n, "max-age", &max_age))) goto fail;
    if ((e = tangstd__response_opt_bool(ctx, specs, n, "secure", true, &secure))) goto fail;
    if ((e = tangstd__response_opt_bool(ctx, specs, n, "http-only", true, &http_only))) goto fail;
    if ((e = tangstd__response_parse_same_site(s[3], &same_site))) goto fail;
    if (same_site == TANGSTD_RESPONSE_SAME_SITE_NONE_MODE && !secure) {
        e = tangine_errorf("response: Cookie: same-site none needs secure");
        goto fail;
    }
    out->name = name;
    out->value = s[2];
    out->path = s[0];
    out->domain = s[1];
    free(s[3]);
    out->max_age = max_age;
    out->secure = secure;
    out->http_only = http_only;
    out->same_site = same_site;
    return NULL;
fail:
    free(name);
    for (int i = 0; i < 4; i++) free(s[i]);
    return e;
}

tangine_error *tangstd_response_cookie(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                        void *user_data) {
    (void)user_data;
    tangstd_response_http_cookie c;
    tangine_error *e = tangstd__response_read_cookie(ctx, specs, n_specs, &c);
    if (e) return e;
    return tangstd__response_add_cookie(ctx, &c);
}

tangine_error *tangstd_response_clear_cookie(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                              void *user_data) {
    (void)user_data;
    char *name = NULL, *s[2];
    tangine_error *e = cookie_scope(ctx, specs, n_specs, "ClearCookie", &name, s, 2);
    if (e) return e;
    tangstd_response_http_cookie c = {0};
    c.name = name;
    c.value = strdup("");
    c.path = s[0];
    c.domain = s[1];
    c.max_age = -1;
    c.secure = true;
    c.http_only = true;
    c.same_site = TANGSTD_RESPONSE_SAME_SITE_LAX_MODE;
    if (!c.value) {
        tangstd__response_cookie_clear(&c);
        return tangine_errorf("out of memory");
    }
    return tangstd__response_add_cookie(ctx, &c);
}

tangine_error *tangstd_response_header(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                        void *user_data) {
    (void)user_data;
    char *name = NULL, *value = NULL;
    tangine_error *e = tangstd__arg_string(ctx, specs, n_specs, "name", &name);
    if (e) return e;
    if (name[0] == '\0') {
        free(name);
        return tangine_errorf("response: Header: name is empty");
    }
    e = tangstd__arg_string(ctx, specs, n_specs, "value", &value);
    if (e) { free(name); return e; }
    tangstd_response_value cur;
    tangstd_response_from(ctx, &cur);
    e = tangstd__response_header_add(&cur, name, value);
    free(name);
    free(value);
    if (e) {
        tangstd_response_value_clear(&cur);
        return e;
    }
    return tangstd__response_store(ctx, &cur);
}
