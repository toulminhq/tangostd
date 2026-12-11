#define _POSIX_C_SOURCE 200809L
#include "response_internal.h"
#include "../internal/internal.h"

#include <stdlib.h>
#include <string.h>

/* do 함수(JSON, JSONStatus, NoContent, Redirect, File, Cookie, ClearCookie, Header)와 readCookie·readFileData. */

toulmin_error *tangostd_response_json(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                      void *user_data) {
    (void)user_data;
    toulmin_value *body = toulmin_value_map();
    if (!body) return toulmin_errorf("out of memory");
    for (size_t i = 0; i < n_specs; i++) {
        const char *name = toulmin_in_spec_name(specs[i]);
        if (!name) continue;
        toulmin_value *v = NULL;
        toulmin_specs_get(ctx, specs, n_specs, name, &v);
        if (!v) v = toulmin_value_nil();
        if (toulmin_value_map_set(body, name, v) != TOULMIN_OK) {
            toulmin_value_release(body);
            return toulmin_errorf("out of memory");
        }
    }
    tangostd_response_value next = {0};
    next.kind = TANGOSTD_RESPONSE_KIND_JSON;
    next.body = body;
    return tangostd__response_set_kind(ctx, &next);
}

toulmin_error *tangostd_response_json_status(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                             void *user_data) {
    (void)user_data;
    int64_t status = 0;
    toulmin_error *e = tangostd__arg_int(ctx, specs, n_specs, "status", &status);
    if (e) return e;
    if (status < 100 || status > 599)
        return toulmin_errorf("response: JSONStatus: status %lld is not an HTTP status", (long long)status);
    toulmin_value *body = NULL;
    e = toulmin_opt_arg(ctx, specs, n_specs, "body", TOULMIN_VALUE_MAP, &body);
    if (e) return e;
    if (!body && !(body = toulmin_value_map())) return toulmin_errorf("out of memory");
    tangostd_response_value next = {0};
    next.kind = TANGOSTD_RESPONSE_KIND_JSON;
    next.status = (int)status;
    next.body = body;
    return tangostd__response_set_kind(ctx, &next);
}

toulmin_error *tangostd_response_no_content(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                            void *user_data) {
    (void)specs;
    (void)n_specs;
    (void)user_data;
    tangostd_response_value next = {0};
    next.kind = TANGOSTD_RESPONSE_KIND_NO_CONTENT;
    next.status = 204;
    return tangostd__response_set_kind(ctx, &next);
}

toulmin_error *tangostd_response_redirect(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                          void *user_data) {
    (void)user_data;
    char *location = NULL;
    toulmin_error *e = tangostd__arg_string(ctx, specs, n_specs, "location", &location);
    if (e) return e;
    if (location[0] == '\0') {
        free(location);
        return toulmin_errorf("response: Redirect: location is empty");
    }
    int64_t status = 0;
    e = tangostd__opt_int(ctx, specs, n_specs, "status", &status);
    if (e) { free(location); return e; }
    if (status == 0) status = 302;
    if (!tangostd__response_is_redirect_status(status)) {
        free(location);
        return toulmin_errorf("response: Redirect: status %lld is not 301, 302, 303, 307 or 308", (long long)status);
    }
    tangostd_response_value next = {0};
    next.kind = TANGOSTD_RESPONSE_KIND_REDIRECT;
    next.status = (int)status;
    next.location = location;
    return tangostd__response_set_kind(ctx, &next);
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

toulmin_error *tangostd__response_read_file_data(toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                                                 tangostd_response_file_data *out) {
    memset(out, 0, sizeof *out);
    static const char *const names[] = {"path", "content", "filename", "content-type", "disposition"};
    char *s[5];
    toulmin_error *e = tangostd__response_opt_strings(ctx, specs, n, names, 5, s);
    if (e) return e;
    toulmin_value *cv = NULL;
    bool has_content = toulmin_specs_get(ctx, specs, n, "content", &cv);
    toulmin_value_release(cv);
    tangostd_response_file_data f = {0};
    f.path = s[0];
    f.filename = s[2];
    f.content_type = s[3];
    f.disposition = s[4];
    char *content = s[1];
    if ((f.path[0] == '\0') == !has_content) {
        e = toulmin_errorf("response: File: give exactly one of path and content");
        goto fail;
    }
    if (tangostd__response_has_dot_dot(f.path)) {
        char *q = tangostd__response_quote(f.path);
        e = toulmin_errorf("response: File: path %s has a \"..\" element", q ? q : f.path);
        free(q);
        goto fail;
    }
    if (has_content) {
        f.content_len = strlen(content);
        f.content = (unsigned char *)content;
        content = NULL;
    } else if (f.filename[0] == '\0') {
        char *b = path_base(f.path);
        if (!b) { e = toulmin_errorf("out of memory"); goto fail; }
        free(f.filename);
        f.filename = b;
    }
    if (f.content_type[0] == '\0') {
        free(f.content_type);
        if (!(f.content_type = strdup(tangostd__response_content_type_of(f.filename)))) {
            e = toulmin_errorf("out of memory");
            goto fail;
        }
    }
    if (f.disposition[0] == '\0') {
        free(f.disposition);
        if (!(f.disposition = strdup("attachment"))) { e = toulmin_errorf("out of memory"); goto fail; }
    }
    if (strcmp(f.disposition, "attachment") != 0 && strcmp(f.disposition, "inline") != 0) {
        char *q = tangostd__response_quote(f.disposition);
        e = toulmin_errorf("response: File: disposition %s is not attachment or inline", q ? q : f.disposition);
        free(q);
        goto fail;
    }
    free(content);
    *out = f;
    return NULL;
fail:
    free(content);
    tangostd__response_file_data_clear(&f);
    return e;
}

toulmin_error *tangostd_response_file(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                      void *user_data) {
    (void)user_data;
    tangostd_response_value next = {0};
    toulmin_error *e = tangostd__response_read_file_data(ctx, specs, n_specs, &next.file);
    if (e) return e;
    next.kind = TANGOSTD_RESPONSE_KIND_FILE;
    return tangostd__response_set_kind(ctx, &next);
}

toulmin_error *tangostd__response_read_cookie(toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                                              tangostd_response_http_cookie *out) {
    memset(out, 0, sizeof *out);
    char *name = NULL;
    toulmin_error *e = tangostd__arg_string(ctx, specs, n, "name", &name);
    if (e) return e;
    if (name[0] == '\0') {
        free(name);
        return toulmin_errorf("response: Cookie: name is empty");
    }
    static const char *const names[] = {"value", "path", "domain", "same-site"};
    char *s[4];
    e = tangostd__response_opt_strings(ctx, specs, n, names, 4, s);
    if (e) { free(name); return e; }
    int64_t max_age = 0;
    bool secure = false, http_only = false;
    int same_site = 0;
    if ((e = tangostd__opt_int(ctx, specs, n, "max-age", &max_age))) goto fail;
    if ((e = tangostd__response_opt_bool(ctx, specs, n, "secure", true, &secure))) goto fail;
    if ((e = tangostd__response_opt_bool(ctx, specs, n, "http-only", true, &http_only))) goto fail;
    if ((e = tangostd__response_parse_same_site(s[3], &same_site))) goto fail;
    if (same_site == TANGOSTD_RESPONSE_SAME_SITE_NONE_MODE && !secure) {
        e = toulmin_errorf("response: Cookie: same-site none needs secure");
        goto fail;
    }
    if (s[1][0] == '\0') {
        free(s[1]);
        if (!(s[1] = strdup("/"))) { e = toulmin_errorf("out of memory"); goto fail; }
    }
    out->name = name;
    out->value = s[0];
    out->path = s[1];
    out->domain = s[2];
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

toulmin_error *tangostd_response_cookie(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                        void *user_data) {
    (void)user_data;
    tangostd_response_http_cookie c;
    toulmin_error *e = tangostd__response_read_cookie(ctx, specs, n_specs, &c);
    if (e) return e;
    return tangostd__response_add_cookie(ctx, &c);
}

toulmin_error *tangostd_response_clear_cookie(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                              void *user_data) {
    (void)user_data;
    char *name = NULL;
    toulmin_error *e = tangostd__arg_string(ctx, specs, n_specs, "name", &name);
    if (e) return e;
    if (name[0] == '\0') {
        free(name);
        return toulmin_errorf("response: ClearCookie: name is empty");
    }
    static const char *const names[] = {"path", "domain"};
    char *s[2];
    e = tangostd__response_opt_strings(ctx, specs, n_specs, names, 2, s);
    if (e) { free(name); return e; }
    if (s[0][0] == '\0') {
        free(s[0]);
        if (!(s[0] = strdup("/"))) {
            free(name);
            free(s[1]);
            return toulmin_errorf("out of memory");
        }
    }
    tangostd_response_http_cookie c = {0};
    c.name = name;
    c.value = strdup("");
    c.path = s[0];
    c.domain = s[1];
    c.max_age = -1;
    c.secure = true;
    c.http_only = true;
    c.same_site = TANGOSTD_RESPONSE_SAME_SITE_LAX_MODE;
    if (!c.value) {
        tangostd__response_cookie_clear(&c);
        return toulmin_errorf("out of memory");
    }
    return tangostd__response_add_cookie(ctx, &c);
}

toulmin_error *tangostd_response_header(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                        void *user_data) {
    (void)user_data;
    char *name = NULL, *value = NULL;
    toulmin_error *e = tangostd__arg_string(ctx, specs, n_specs, "name", &name);
    if (e) return e;
    if (name[0] == '\0') {
        free(name);
        return toulmin_errorf("response: Header: name is empty");
    }
    e = tangostd__arg_string(ctx, specs, n_specs, "value", &value);
    if (e) { free(name); return e; }
    tangostd_response_value cur;
    tangostd_response_from(ctx, &cur);
    e = tangostd__response_header_add(&cur, name, value);
    free(name);
    free(value);
    if (e) {
        tangostd_response_value_clear(&cur);
        return e;
    }
    return tangostd__response_store(ctx, &cur);
}
