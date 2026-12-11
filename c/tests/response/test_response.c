#define _POSIX_C_SOURCE 200809L
#include <tangostd/response.h>

#include <stdlib.h>
#include <string.h>

#include "../../src/response/response_internal.h"
#include "test.h"

/* Go response 패키지 시험(*_test.go) 대응. */

static toulmin_spec *in_str(const char *name, const char *v) { return toulmin_in_spec_value(name, toulmin_value_string(v)); }
static toulmin_spec *in_int(const char *name, int64_t v) { return toulmin_in_spec_value(name, toulmin_value_int(v)); }
static toulmin_spec *in_bool(const char *name, bool v) { return toulmin_in_spec_value(name, toulmin_value_bool(v)); }
static toulmin_spec *in_path1(const char *name, const char *p0) {
    const char *p[1] = {p0};
    return toulmin_in_spec_path(name, p, 1);
}
static toulmin_spec *in_path2(const char *name, const char *p0, const char *p1) {
    const char *p[2] = {p0, p1};
    return toulmin_in_spec_path(name, p, 2);
}
static void free_specs(toulmin_spec **s, size_t n) {
    for (size_t i = 0; i < n; i++) toulmin_spec_free(s[i]);
}
static toulmin_context *new_ctx(void) {
    toulmin_context *ctx = toulmin_map_context_create();
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    return ctx;
}
static bool kind_is(const tangostd_response_value *v, const char *k) {
    return strcmp(v->kind ? v->kind : "", k) == 0;
}
static bool str_is(const char *a, const char *b) { return strcmp(a ? a : "", b) == 0; }
static toulmin_value *mget(const toulmin_value *m, const char *k) {
    toulmin_value *v = NULL;
    toulmin_value_map_get(m, k, &v);
    return v;
}

/* 오류가 나야 하면 true이고 오류는 놓는다 */
static bool fails(toulmin_error *e) {
    bool bad = e != NULL;
    toulmin_error_free(e);
    return bad;
}

typedef toulmin_error *(*do_fn)(toulmin_context *, toulmin_spec *const *, size_t, void *);
static bool run_ok(do_fn f, toulmin_context *ctx, toulmin_spec **s, size_t n) {
    toulmin_error *e = f(ctx, s, n, NULL);
    if (e) fprintf(stderr, "unexpected: %s\n", toulmin_error_message(e));
    free_specs(s, n);
    return !fails(e);
}
static bool run_bad(do_fn f, toulmin_context *ctx, toulmin_spec **s, size_t n) {
    toulmin_error *e = f(ctx, s, n, NULL);
    free_specs(s, n);
    return fails(e);
}

static const tangostd_response_http_header *header_of(const tangostd_response_value *v, const char *name) {
    for (size_t i = 0; i < v->n_headers; i++)
        if (strcmp(v->headers[i].name, name) == 0) return &v->headers[i];
    return NULL;
}
/* http.Header.Get: 첫 값 또는 "" */
static const char *header_get(const tangostd_response_value *v, const char *name) {
    const tangostd_response_http_header *h = header_of(v, name);
    return h && h->n_values ? h->values[0] : "";
}

static bool cookie_is(const tangostd_response_http_cookie *c, const char *name, const char *value, const char *path,
                      const char *domain, int64_t max_age, bool secure, bool http_only, int same_site) {
    return str_is(c->name, name) && str_is(c->value, value) && str_is(c->path, path) && str_is(c->domain, domain) &&
           c->max_age == max_age && c->secure == secure && c->http_only == http_only && c->same_site == same_site;
}

/* TestAddCookie */
static void test_add_cookie(void) {
    toulmin_context *ctx = new_ctx();
    tangostd_response_http_cookie c = {.name = strdup("a")};
    ASSERT_NULL(tangostd__response_add_cookie(ctx, &c));
    tangostd_response_value before, got;
    tangostd_response_from(ctx, &before);
    c = (tangostd_response_http_cookie){.name = strdup("b")};
    ASSERT_NULL(tangostd__response_add_cookie(ctx, &c));
    tangostd_response_from(ctx, &got);
    ASSERT_TRUE(before.n_cookies == 1 && got.n_cookies == 2 && str_is(got.cookies[1].name, "b"));
    tangostd_response_value_clear(&before);
    tangostd_response_value_clear(&got);
    toulmin_map_context_destroy(ctx);
}

/* TestClearCookie */
static void test_clear_cookie(void) {
    toulmin_context *ctx = new_ctx();
    ASSERT_TRUE(run_ok(tangostd_response_clear_cookie, ctx, (toulmin_spec *[]){in_str("name", "sid")}, 1));
    ASSERT_TRUE(run_ok(tangostd_response_clear_cookie, ctx,
                       (toulmin_spec *[]){in_str("name", "r"), in_str("path", "/auth"), in_str("domain", "ex.com")}, 3));
    tangostd_response_value got;
    ASSERT_TRUE(tangostd_response_from(ctx, &got));
    ASSERT_TRUE(got.n_cookies == 2 && kind_is(&got, ""));
    if (got.n_cookies == 2) {
        ASSERT_TRUE(cookie_is(&got.cookies[0], "sid", "", "/", "", -1, true, true, TANGOSTD_RESPONSE_SAME_SITE_LAX_MODE));
        ASSERT_TRUE(
            cookie_is(&got.cookies[1], "r", "", "/auth", "ex.com", -1, true, true, TANGOSTD_RESPONSE_SAME_SITE_LAX_MODE));
    }
    tangostd_response_value_clear(&got);
    ASSERT_TRUE(run_bad(tangostd_response_clear_cookie, ctx, NULL, 0));
    ASSERT_TRUE(run_bad(tangostd_response_clear_cookie, ctx, (toulmin_spec *[]){in_str("name", "")}, 1));
    ASSERT_TRUE(run_bad(tangostd_response_clear_cookie, ctx, (toulmin_spec *[]){in_str("name", "a"), in_int("path", 1)}, 2));
    toulmin_map_context_destroy(ctx);
}

/* TestContentTypeOf */
static void test_content_type_of(void) {
    ASSERT_TRUE(strncmp(tangostd__response_content_type_of("a.json"), "application/json", 16) == 0);
    ASSERT_STR_EQ(tangostd__response_content_type_of("noext"), "application/octet-stream");
    ASSERT_STR_EQ(tangostd__response_content_type_of("A.PDF"), "application/pdf");
}

/* TestCookie */
static void test_cookie(void) {
    toulmin_context *ctx = new_ctx();
    ASSERT_TRUE(run_ok(tangostd_response_no_content, ctx, NULL, 0));
    ASSERT_TRUE(run_ok(tangostd_response_cookie, ctx, (toulmin_spec *[]){in_str("name", "a")}, 1));
    ASSERT_TRUE(run_ok(tangostd_response_cookie, ctx, (toulmin_spec *[]){in_str("name", "b")}, 1));
    tangostd_response_value got;
    tangostd_response_from(ctx, &got);
    ASSERT_TRUE(kind_is(&got, TANGOSTD_RESPONSE_KIND_NO_CONTENT) && got.n_cookies == 2 && str_is(got.cookies[1].name, "b"));
    tangostd_response_value_clear(&got);
    ASSERT_TRUE(run_bad(tangostd_response_cookie, ctx, NULL, 0));
    toulmin_map_context_destroy(ctx);
}

/* TestFile */
static void test_file(void) {
    toulmin_context *ctx = new_ctx();
    ASSERT_TRUE(run_ok(tangostd_response_file, ctx, (toulmin_spec *[]){in_str("content", "hi"), in_str("filename", "a.txt")}, 2));
    tangostd_response_value got;
    tangostd_response_from(ctx, &got);
    ASSERT_TRUE(kind_is(&got, TANGOSTD_RESPONSE_KIND_FILE) && got.status == 0);
    ASSERT_TRUE(got.file.content && got.file.content_len == 2 && memcmp(got.file.content, "hi", 2) == 0);
    ASSERT_STR_EQ(got.file.disposition, "attachment");
    tangostd_response_value_clear(&got);
    ASSERT_TRUE(run_bad(tangostd_response_file, ctx, NULL, 0));
    toulmin_map_context_destroy(ctx);
}

/* TestFrom */
static void test_from(void) {
    toulmin_context *ctx = new_ctx();
    tangostd_response_value v;
    ASSERT_FALSE(tangostd_response_from(ctx, &v));
    ctx->set(ctx, "response", toulmin_value_map());
    ASSERT_FALSE(tangostd_response_from(ctx, &v));
    tangostd_response_value j = {.kind = TANGOSTD_RESPONSE_KIND_JSON};
    ASSERT_NULL(tangostd__response_store(ctx, &j));
    ASSERT_TRUE(tangostd_response_from(ctx, &v) && kind_is(&v, TANGOSTD_RESPONSE_KIND_JSON));
    tangostd_response_value_clear(&v);
    toulmin_map_context_destroy(ctx);
}

/* TestFuncs */
static void test_funcs(void) {
    toulmin_error *e = toulmin_registry_check(&tangostd_response_funcs, "src/response");
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    toulmin_error_free(e);
}

/* TestHasDotDot */
static void test_has_dot_dot(void) {
    static const struct { const char *path; bool bad; } cases[] = {
        {"uploads/../../etc/passwd", true}, {"../secret", true},           {"uploads\\..\\secret", true},
        {"/abs/..", true},                  {"uploads/a..b.txt", false},   {"uploads/report.pdf", false},
        {"/var/data/x.csv", false},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        ASSERT_TRUE(tangostd__response_has_dot_dot(cases[i].path) == cases[i].bad);
        toulmin_context *ctx = new_ctx();
        toulmin_spec *s[1] = {in_str("path", cases[i].path)};
        toulmin_error *e = tangostd_response_file(ctx, s, 1, NULL);
        ASSERT_TRUE((e != NULL) == cases[i].bad);
        toulmin_error_free(e);
        free_specs(s, 1);
        toulmin_map_context_destroy(ctx);
    }
}

/* TestHeader */
static void test_header(void) {
    toulmin_context *ctx = new_ctx();
    ASSERT_TRUE(run_ok(tangostd_response_header, ctx, (toulmin_spec *[]){in_str("name", "x-a"), in_str("value", "1")}, 2));
    tangostd_response_value before, got;
    tangostd_response_from(ctx, &before);
    ASSERT_TRUE(run_ok(tangostd_response_redirect, ctx, (toulmin_spec *[]){in_str("location", "/")}, 1));
    ASSERT_TRUE(run_ok(tangostd_response_header, ctx, (toulmin_spec *[]){in_str("name", "X-A"), in_str("value", "2")}, 2));
    tangostd_response_from(ctx, &got);
    const tangostd_response_http_header *h = header_of(&got, "X-A");
    const tangostd_response_http_header *hb = header_of(&before, "X-A");
    ASSERT_TRUE(kind_is(&got, TANGOSTD_RESPONSE_KIND_REDIRECT));
    ASSERT_TRUE(h && h->n_values == 2 && str_is(h->values[0], "1") && str_is(h->values[1], "2"));
    ASSERT_TRUE(hb && hb->n_values == 1);
    tangostd_response_value_clear(&before);
    tangostd_response_value_clear(&got);
    ASSERT_TRUE(run_bad(tangostd_response_header, ctx, NULL, 0));
    ASSERT_TRUE(run_bad(tangostd_response_header, ctx, (toulmin_spec *[]){in_str("name", ""), in_str("value", "v")}, 2));
    ASSERT_TRUE(run_bad(tangostd_response_header, ctx, (toulmin_spec *[]){in_str("name", "n")}, 1));
    toulmin_map_context_destroy(ctx);
}

/* TestIsRedirectStatus */
static void test_is_redirect_status(void) {
    static const struct { int64_t s; bool want; } cases[] = {{301, true}, {302, true},  {303, true},  {307, true},
                                                            {308, true}, {300, false}, {304, false}, {200, false}};
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++)
        ASSERT_TRUE(tangostd__response_is_redirect_status(cases[i].s) == cases[i].want);
}

/* TestJSONStatus */
static void test_json_status(void) {
    toulmin_context *ctx = new_ctx();
    toulmin_value *body = toulmin_value_map();
    toulmin_value_map_set(body, "job", toulmin_value_string("j1"));
    ASSERT_TRUE(run_ok(tangostd_response_json_status, ctx,
                       (toulmin_spec *[]){in_int("status", 202), toulmin_in_spec_value("body", body)}, 2));
    tangostd_response_value got;
    tangostd_response_from(ctx, &got);
    const toulmin_value *job = mget(got.body, "job");
    ASSERT_TRUE(kind_is(&got, TANGOSTD_RESPONSE_KIND_JSON) && got.status == 202 && toulmin_value_len(got.body) == 1 &&
                job && str_is(toulmin_value_as_string(job, NULL), "j1"));
    tangostd_response_value_clear(&got);
    ASSERT_TRUE(run_ok(tangostd_response_json_status, ctx, (toulmin_spec *[]){in_int("status", 201)}, 1));
    tangostd_response_from(ctx, &got);
    ASSERT_TRUE(got.status == 201 && toulmin_value_kind_of(got.body) == TOULMIN_VALUE_MAP && toulmin_value_len(got.body) == 0);
    tangostd_response_value_clear(&got);
    ASSERT_TRUE(run_bad(tangostd_response_json_status, ctx, NULL, 0));
    ASSERT_TRUE(run_bad(tangostd_response_json_status, ctx, (toulmin_spec *[]){in_int("status", 99)}, 1));
    ASSERT_TRUE(run_bad(tangostd_response_json_status, ctx, (toulmin_spec *[]){in_int("status", 600)}, 1));
    ASSERT_TRUE(
        run_bad(tangostd_response_json_status, ctx, (toulmin_spec *[]){in_int("status", 200), in_str("body", "x")}, 2));
    toulmin_map_context_destroy(ctx);
}

/* TestJSON */
static void test_json(void) {
    toulmin_context *ctx = new_ctx();
    toulmin_value *user = toulmin_value_map();
    toulmin_value_map_set(user, "id", toulmin_value_int(7));
    toulmin_value_map_set(user, "email", toulmin_value_string("a@b.c"));
    ctx->set(ctx, "user", user);
    ASSERT_TRUE(run_ok(tangostd_response_header, ctx, (toulmin_spec *[]){in_str("name", "X-A"), in_str("value", "1")}, 2));
    const char *xp[1] = {"x"};
    ASSERT_TRUE(run_ok(tangostd_response_json, ctx,
                       (toulmin_spec *[]){in_path1("user", "user"), in_path2("id", "user", "id"),
                                          in_str("access_token", "tok"), in_int("total", 3), in_path1("missing", "nope"),
                                          toulmin_out_spec("x", xp, 1)},
                       6));
    tangostd_response_value got;
    tangostd_response_from(ctx, &got);
    ASSERT_TRUE(kind_is(&got, TANGOSTD_RESPONSE_KIND_JSON) && got.status == 0 && toulmin_value_len(got.body) == 5);
    const toulmin_value *u = mget(got.body, "user");
    ASSERT_TRUE(toulmin_value_kind_of(u) == TOULMIN_VALUE_MAP && toulmin_value_len(u) == 2);
    ASSERT_TRUE(toulmin_value_as_int(mget(got.body, "id")) == 7);
    ASSERT_STR_EQ(toulmin_value_as_string(mget(got.body, "access_token"), NULL), "tok");
    ASSERT_TRUE(toulmin_value_as_int(mget(got.body, "total")) == 3);
    ASSERT_TRUE(toulmin_value_kind_of(mget(got.body, "missing")) == TOULMIN_VALUE_NIL);
    ASSERT_STR_EQ(header_get(&got, "X-A"), "1");
    tangostd_response_value_clear(&got);
    ASSERT_NULL(ctx->get(ctx, "x"));
    ASSERT_TRUE(run_ok(tangostd_response_json, ctx, NULL, 0));
    tangostd_response_from(ctx, &got);
    ASSERT_TRUE(toulmin_value_kind_of(got.body) == TOULMIN_VALUE_MAP && toulmin_value_len(got.body) == 0);
    tangostd_response_value_clear(&got);
    toulmin_map_context_destroy(ctx);
}

/* TestNoContent */
static void test_no_content(void) {
    toulmin_context *ctx = new_ctx();
    ASSERT_TRUE(run_ok(tangostd_response_cookie, ctx, (toulmin_spec *[]){in_str("name", "a")}, 1));
    ASSERT_TRUE(run_ok(tangostd_response_json, ctx, (toulmin_spec *[]){in_str("x", "1")}, 1));
    ASSERT_TRUE(run_ok(tangostd_response_no_content, ctx, NULL, 0));
    tangostd_response_value got;
    tangostd_response_from(ctx, &got);
    ASSERT_TRUE(kind_is(&got, TANGOSTD_RESPONSE_KIND_NO_CONTENT) && got.status == 204 && got.body == NULL &&
                got.n_cookies == 1);
    tangostd_response_value_clear(&got);
    toulmin_map_context_destroy(ctx);
}

/* TestOptBool */
static void test_opt_bool(void) {
    toulmin_context *ctx = new_ctx();
    bool v = false;
    ASSERT_TRUE(tangostd__response_opt_bool(ctx, NULL, 0, "s", true, &v) == NULL && v);
    toulmin_spec *s1[1] = {in_bool("s", false)};
    v = true;
    ASSERT_TRUE(tangostd__response_opt_bool(ctx, s1, 1, "s", true, &v) == NULL && !v);
    toulmin_spec *s2[1] = {in_str("s", "no")};
    ASSERT_TRUE(fails(tangostd__response_opt_bool(ctx, s2, 1, "s", true, &v)));
    free_specs(s1, 1);
    free_specs(s2, 1);
    toulmin_map_context_destroy(ctx);
}

/* TestOptStrings */
static void test_opt_strings(void) {
    toulmin_context *ctx = new_ctx();
    static const char *const ab[] = {"a", "b"};
    char *out[2];
    toulmin_spec *s1[1] = {in_str("a", "x")};
    ASSERT_NULL(tangostd__response_opt_strings(ctx, s1, 1, ab, 2, out));
    ASSERT_TRUE(str_is(out[0], "x") && out[1] && str_is(out[1], ""));
    free(out[0]);
    free(out[1]);
    toulmin_spec *s2[1] = {in_int("a", 1)};
    ASSERT_TRUE(fails(tangostd__response_opt_strings(ctx, s2, 1, ab, 1, out)));
    free_specs(s1, 1);
    free_specs(s2, 1);
    toulmin_map_context_destroy(ctx);
}

/* TestParseSameSite */
static void test_parse_same_site(void) {
    static const struct { const char *s; int want; } cases[] = {
        {"", TANGOSTD_RESPONSE_SAME_SITE_LAX_MODE},
        {"Lax", TANGOSTD_RESPONSE_SAME_SITE_LAX_MODE},
        {"strict", TANGOSTD_RESPONSE_SAME_SITE_STRICT_MODE},
        {"NONE", TANGOSTD_RESPONSE_SAME_SITE_NONE_MODE},
    };
    int got = 0;
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++)
        ASSERT_TRUE(tangostd__response_parse_same_site(cases[i].s, &got) == NULL && got == cases[i].want);
    toulmin_error *e = tangostd__response_parse_same_site("loose", &got);
    ASSERT_STR_EQ(e ? toulmin_error_message(e) : NULL, "response: Cookie: same-site \"loose\" is not lax, strict or none");
    toulmin_error_free(e);
}

static bool read_cookie_bad(toulmin_context *ctx, toulmin_spec **s, size_t n) {
    tangostd_response_http_cookie c;
    toulmin_error *e = tangostd__response_read_cookie(ctx, s, n, &c);
    free_specs(s, n);
    return fails(e);
}

/* TestReadCookie */
static void test_read_cookie(void) {
    toulmin_context *ctx = new_ctx();
    tangostd_response_http_cookie c;
    toulmin_spec *s1[2] = {in_str("name", "sid"), in_str("value", "v")};
    ASSERT_NULL(tangostd__response_read_cookie(ctx, s1, 2, &c));
    ASSERT_TRUE(cookie_is(&c, "sid", "v", "/", "", 0, true, true, TANGOSTD_RESPONSE_SAME_SITE_LAX_MODE));
    tangostd__response_cookie_clear(&c);
    free_specs(s1, 2);
    toulmin_spec *s2[7] = {in_str("name", "c"),     in_str("path", "/api"),      in_str("domain", "ex.com"),
                           in_int("max-age", 60),   in_bool("secure", true),     in_bool("http-only", false),
                           in_str("same-site", "none")};
    ASSERT_NULL(tangostd__response_read_cookie(ctx, s2, 7, &c));
    ASSERT_TRUE(cookie_is(&c, "c", "", "/api", "ex.com", 60, true, false, TANGOSTD_RESPONSE_SAME_SITE_NONE_MODE));
    tangostd__response_cookie_clear(&c);
    free_specs(s2, 7);
    ASSERT_TRUE(read_cookie_bad(ctx, NULL, 0));
    ASSERT_TRUE(read_cookie_bad(ctx, (toulmin_spec *[]){in_str("name", "")}, 1));
    ASSERT_TRUE(read_cookie_bad(ctx, (toulmin_spec *[]){in_str("name", "c"), in_int("value", 1)}, 2));
    ASSERT_TRUE(read_cookie_bad(ctx, (toulmin_spec *[]){in_str("name", "c"), in_str("max-age", "1")}, 2));
    ASSERT_TRUE(read_cookie_bad(ctx, (toulmin_spec *[]){in_str("name", "c"), in_str("secure", "yes")}, 2));
    ASSERT_TRUE(read_cookie_bad(ctx, (toulmin_spec *[]){in_str("name", "c"), in_str("http-only", "yes")}, 2));
    ASSERT_TRUE(read_cookie_bad(ctx, (toulmin_spec *[]){in_str("name", "c"), in_str("same-site", "x")}, 2));
    ASSERT_TRUE(read_cookie_bad(
        ctx, (toulmin_spec *[]){in_str("name", "c"), in_str("same-site", "none"), in_bool("secure", false)}, 3));
    toulmin_map_context_destroy(ctx);
}

static bool file_is(const tangostd_response_file_data *f, const char *path, const char *content, const char *filename,
                    const char *ctype, const char *disp) {
    bool content_ok = content ? (f->content && f->content_len == strlen(content) &&
                                 memcmp(f->content, content, f->content_len) == 0)
                              : f->content == NULL;
    return content_ok && str_is(f->path, path) && str_is(f->filename, filename) && str_is(f->content_type, ctype) &&
           str_is(f->disposition, disp);
}

static bool read_file_bad(toulmin_context *ctx, toulmin_spec **s, size_t n) {
    tangostd_response_file_data f;
    toulmin_error *e = tangostd__response_read_file_data(ctx, s, n, &f);
    free_specs(s, n);
    return fails(e);
}

/* TestReadFileData */
static void test_read_file_data(void) {
    toulmin_context *ctx = new_ctx();
    ctx->set(ctx, "data", toulmin_value_string("PDF"));
    tangostd_response_file_data f;

    toulmin_spec *s1[1] = {in_str("path", "/srv/docs/r.pdf")};
    ASSERT_NULL(tangostd__response_read_file_data(ctx, s1, 1, &f));
    ASSERT_TRUE(file_is(&f, "/srv/docs/r.pdf", NULL, "r.pdf", "application/pdf", "attachment"));
    tangostd__response_file_data_clear(&f);
    free_specs(s1, 1);

    toulmin_spec *s2[3] = {in_path1("content", "data"), in_str("filename", "x.unknownext"), in_str("disposition", "inline")};
    ASSERT_NULL(tangostd__response_read_file_data(ctx, s2, 3, &f));
    ASSERT_TRUE(file_is(&f, "", "PDF", "x.unknownext", "application/octet-stream", "inline"));
    tangostd__response_file_data_clear(&f);
    free_specs(s2, 3);

    toulmin_spec *s3[3] = {in_str("path", "/a/b"), in_str("filename", "c.bin"), in_str("content-type", "text/csv")};
    ASSERT_NULL(tangostd__response_read_file_data(ctx, s3, 3, &f));
    ASSERT_TRUE(file_is(&f, "/a/b", NULL, "c.bin", "text/csv", "attachment"));
    tangostd__response_file_data_clear(&f);
    free_specs(s3, 3);

    ASSERT_TRUE(read_file_bad(ctx, NULL, 0));
    ASSERT_TRUE(read_file_bad(ctx, (toulmin_spec *[]){in_str("path", "/a"), in_str("content", "x")}, 2));
    ASSERT_TRUE(read_file_bad(ctx, (toulmin_spec *[]){in_int("path", 1)}, 1));
    toulmin_spec *s4[1] = {in_str("path", "/srv/../etc/passwd")};
    toulmin_error *e = tangostd__response_read_file_data(ctx, s4, 1, &f);
    ASSERT_STR_EQ(e ? toulmin_error_message(e) : NULL, "response: File: path \"/srv/../etc/passwd\" has a \"..\" element");
    toulmin_error_free(e);
    free_specs(s4, 1);
    ASSERT_TRUE(read_file_bad(ctx, (toulmin_spec *[]){in_str("path", "/a"), in_str("disposition", "download")}, 2));
    toulmin_map_context_destroy(ctx);
}

/* TestRedirect */
static void test_redirect(void) {
    toulmin_context *ctx = new_ctx();
    ASSERT_TRUE(run_ok(tangostd_response_redirect, ctx, (toulmin_spec *[]){in_str("location", "/home")}, 1));
    tangostd_response_value got;
    tangostd_response_from(ctx, &got);
    ASSERT_TRUE(kind_is(&got, TANGOSTD_RESPONSE_KIND_REDIRECT) && got.status == 302 && str_is(got.location, "/home"));
    tangostd_response_value_clear(&got);
    ASSERT_TRUE(run_ok(tangostd_response_redirect, ctx, (toulmin_spec *[]){in_str("location", "/home"), in_int("status", 303)}, 2));
    tangostd_response_from(ctx, &got);
    ASSERT_TRUE(got.status == 303);
    tangostd_response_value_clear(&got);
    ASSERT_TRUE(run_bad(tangostd_response_redirect, ctx, NULL, 0));
    ASSERT_TRUE(run_bad(tangostd_response_redirect, ctx, (toulmin_spec *[]){in_str("location", "")}, 1));
    ASSERT_TRUE(run_bad(tangostd_response_redirect, ctx, (toulmin_spec *[]){in_str("location", "/home"), in_str("status", "x")}, 2));
    ASSERT_TRUE(run_bad(tangostd_response_redirect, ctx, (toulmin_spec *[]){in_str("location", "/home"), in_int("status", 200)}, 2));
    toulmin_map_context_destroy(ctx);
}

/* TestSetKind */
static void test_set_kind(void) {
    toulmin_context *ctx = new_ctx();
    tangostd_response_value v = {.kind = TANGOSTD_RESPONSE_KIND_JSON, .body = toulmin_value_map()};
    toulmin_value_map_set(v.body, "a", toulmin_value_int(1));
    ASSERT_NULL(tangostd__response_header_add(&v, "X", "1"));
    v.cookies = calloc(1, sizeof *v.cookies);
    v.cookies[0].name = strdup("c");
    v.n_cookies = 1;
    ASSERT_NULL(tangostd__response_store(ctx, &v));
    tangostd_response_value next = {.kind = TANGOSTD_RESPONSE_KIND_NO_CONTENT, .status = 204};
    ASSERT_NULL(tangostd__response_set_kind(ctx, &next));
    tangostd_response_value got;
    tangostd_response_from(ctx, &got);
    ASSERT_TRUE(kind_is(&got, TANGOSTD_RESPONSE_KIND_NO_CONTENT) && got.body == NULL && str_is(header_get(&got, "X"), "1") &&
                got.n_cookies == 1);
    tangostd_response_value_clear(&got);
    toulmin_map_context_destroy(ctx);
}

void run_tests(void) {
    test_add_cookie();
    test_clear_cookie();
    test_content_type_of();
    test_cookie();
    test_file();
    test_from();
    test_funcs();
    test_has_dot_dot();
    test_header();
    test_is_redirect_status();
    test_json_status();
    test_json();
    test_no_content();
    test_opt_bool();
    test_opt_strings();
    test_parse_same_site();
    test_read_cookie();
    test_read_file_data();
    test_redirect();
    test_set_kind();
}
