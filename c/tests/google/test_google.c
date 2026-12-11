#define _POSIX_C_SOURCE 200809L
#include <tangostd/errors.h>
#include <tangostd/google.h>

#include <stdlib.h>
#include <string.h>

#include "../../src/google/google_internal.h"
#include "../../src/internal/internal.h"
#include "test.h"

/* Go google 패키지 시험(*_test.go) 대응. HTTP는 가짜 클라이언트(fakeGoogle)로만 한다. */

#define TEST_CLIENT_ID "test-client.apps.googleusercontent.com"

/* --- 도우미 --- */

static toulmin_spec *in_str(const char *name, const char *v) { return toulmin_in_spec_value(name, toulmin_value_string(v)); }
static toulmin_spec *in_int(const char *name, int64_t v) { return toulmin_in_spec_value(name, toulmin_value_int(v)); }
static toulmin_spec *out1(const char *name, const char *p0) {
    const char *p[1] = {p0};
    return toulmin_out_spec(name, p, 1);
}
static void free_specs(toulmin_spec **s, size_t n) {
    for (size_t i = 0; i < n; i++) toulmin_spec_free(s[i]);
}
static toulmin_context *new_ctx(void) {
    toulmin_context *ctx = toulmin_map_context_create();
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    return ctx;
}
static char *repeat(const char *s, size_t n) {
    size_t l = strlen(s);
    char *out = malloc(l * n + 1);
    for (size_t i = 0; i < n; i++) memcpy(out + i * l, s, l);
    out[l * n] = '\0';
    return out;
}
static char *unix_str(int64_t delta) { return tangostd__sprintf("%lld", (long long)(tangostd__now() / 1000000000 + delta)); }

/* statusOf: ServiceError면 그 상태, 아니면 0. 오류는 놓는다. */
static int status_of(toulmin_error *e) {
    tangostd_service_error *se = tangostd_errors_as_service_error(e);
    int s = se ? se->status : 0;
    toulmin_error_free(e);
    return s;
}
static bool err_is(toulmin_error *e, const char *msg) {
    bool ok = e && strcmp(toulmin_error_message(e), msg) == 0;
    if (!ok) fprintf(stderr, "  got %s, want %s\n", e ? toulmin_error_message(e) : "<nil>", msg);
    toulmin_error_free(e);
    return ok;
}

/* fakeGoogle: 받은 URL을 적고 정한 상태·본문을 돌려준다. down이면 전송 오류. */
typedef struct fake {
    int         status;
    const char *body;
    size_t      body_len;
    bool        down;
    char       *seen[8];
    size_t      n_seen;
} fake;
static fake fk;

static toulmin_error *fake_get(void *self, const char *url, double timeout, int *status, char **body, size_t *len) {
    fake *f = self;
    (void)timeout;
    *body = NULL;
    *len = 0;
    if (f->down) return toulmin_errorf("down");
    if (f->n_seen < 8) f->seen[f->n_seen++] = strdup(url);
    *status = f->status;
    *body = malloc(f->body_len + 1);
    memcpy(*body, f->body, f->body_len);
    (*body)[f->body_len] = '\0';
    *len = f->body_len;
    return NULL;
}
static void fake_reset(void) {
    for (size_t i = 0; i < fk.n_seen; i++) free(fk.seen[i]);
    memset(&fk, 0, sizeof fk);
}
static void fake_google(int status, const char *body) {
    fake_reset();
    fk.status = status;
    fk.body = body;
    fk.body_len = strlen(body);
    tangostd_google_client c = {&fk, fake_get};
    tangostd_google_init(&c);
}
static void fake_down(void) {
    fake_reset();
    fk.down = true;
    tangostd_google_client c = {&fk, fake_get};
    tangostd_google_init(&c);
}
static void fake_cleanup(void) {
    fake_reset();
    tangostd_google_init(NULL);
}

/* validInfo + 바꿀 값(keys[i] → vals[i]; vals[i] == NULL이면 키를 뺀다, 값은 가져간다) */
static toulmin_value *valid_info_with(size_t n, const char *const *keys, toulmin_value **vals) {
    char *exp = unix_str(3600);
    const char *dk[] = {"iss", "aud", "sub", "email", "email-verified", "exp", "name"};
    const char *dv[] = {"https://accounts.google.com", TEST_CLIENT_ID, "1234567890", "Person@Gmail.com", "true", exp,
                        "홍길동"};
    toulmin_value *m = toulmin_value_map();
    for (size_t i = 0; i < 7; i++) {
        bool over = false;
        for (size_t j = 0; j < n; j++) over = over || strcmp(keys[j], dk[i]) == 0;
        if (!over) toulmin_value_map_set(m, dk[i], toulmin_value_string(dv[i]));
    }
    for (size_t j = 0; j < n; j++)
        if (vals[j]) toulmin_value_map_set(m, keys[j], vals[j]);
    free(exp);
    return m;
}
static toulmin_value *valid_info(void) { return valid_info_with(0, NULL, NULL); }
static toulmin_value *info1(const char *k, toulmin_value *v) { return valid_info_with(1, &k, &v); }
static toulmin_value *S(const char *s) { return toulmin_value_string(s); }
static toulmin_value *S_own(char *s) {
    toulmin_value *v = toulmin_value_string(s);
    free(s);
    return v;
}

static const char *mstr(const toulmin_value *m, const char *k) { return tangostd__google_claim(m, k); }

/* validate: ValidateClaims(tokeninfo=info, client-id-env, out google → g). info는 가져간다. *out은 g(호출자 release) */
static toulmin_error *validate(toulmin_value *info, toulmin_value **out) {
    toulmin_context *ctx = new_ctx();
    toulmin_spec *s[3] = {toulmin_in_spec_value("tokeninfo", info), in_str("client-id-env", "TANGOSTD_GOOGLE_TEST_CLIENT_ID"),
                          out1("google", "g")};
    toulmin_error *e = tangostd_google_validate_claims(ctx, s, 3, NULL);
    if (out) {
        toulmin_value *g = ctx->get(ctx, "g");
        *out = toulmin_value_kind_of(g) == TOULMIN_VALUE_MAP ? toulmin_value_retain(g) : NULL;
    }
    free_specs(s, 3);
    toulmin_map_context_destroy(ctx);
    return e;
}

/* --- 시험 --- */

/* TestAllowedTokeninfoURL */
static void test_allowed_tokeninfo_url(void) {
    static const struct { const char *base; bool ok; } cases[] = {
        {"https://oauth2.googleapis.com", true}, {"https://mock.test:8443", true}, {"http://127.0.0.1:18090", true},
        {"http://localhost:18090", true},        {"http://[::1]:18090", true},     {"http://mock.test:9", false},
        {"http://10.0.0.5", false},              {"ftp://127.0.0.1", false},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        char *u = tangostd__sprintf("%s/tokeninfo", cases[i].base);
        bool got = tangostd__google_allowed_tokeninfo_url(u, NULL);
        if (got != cases[i].ok) fprintf(stderr, "  allowedTokeninfoURL(%s) = %d\n", cases[i].base, got);
        ASSERT_TRUE(got == cases[i].ok);
        free(u);
    }
    toulmin_context *ctx = new_ctx();
    toulmin_spec *s[3] = {in_str("id-token", "a.b.c"), in_str("base-url-env", "TANGOSTD_GOOGLE_TEST_BASE"),
                          out1("tokeninfo", "info")};
    fake_google(200, "{\"aud\":\"x\"}");
    setenv("TANGOSTD_GOOGLE_TEST_BASE", "http://attacker.test", 1);
    ASSERT_TRUE(status_of(tangostd_google_fetch_tokeninfo(ctx, s, 3, NULL)) == 401 && fk.n_seen == 0);
    setenv("TANGOSTD_GOOGLE_TEST_BASE", "http://127.0.0.1:9", 1);
    toulmin_error *e = tangostd_google_fetch_tokeninfo(ctx, s, 3, NULL);
    ASSERT_TRUE(e == NULL && fk.n_seen == 1);
    toulmin_error_free(e);
    fake_google(302, "{\"aud\":\"x\"}");
    ASSERT_TRUE(status_of(tangostd_google_fetch_tokeninfo(ctx, s, 3, NULL)) == 401);
    char *as = repeat("a", TANGOSTD__GOOGLE_MAX_BODY_LEN);
    char *big = tangostd__sprintf("{\"name\":\"%s\"}", as);
    fake_google(200, big);
    ASSERT_TRUE(status_of(tangostd_google_fetch_tokeninfo(ctx, s, 3, NULL)) == 401);
    fake_cleanup();
    free(as);
    free(big);
    unsetenv("TANGOSTD_GOOGLE_TEST_BASE");
    free_specs(s, 3);
    toulmin_map_context_destroy(ctx);
}

/* TestBaseURL */
static void test_base_url(void) {
    const char *env = "TANGOSTD_GOOGLE_TEST_BASE_URL";
    static const struct { const char *env_name, *value, *want; } cases[] = {
        {"", "", TANGOSTD__GOOGLE_DEFAULT_BASE_URL},
        {"TANGOSTD_GOOGLE_TEST_BASE_URL", "  ", TANGOSTD__GOOGLE_DEFAULT_BASE_URL},
        {"TANGOSTD_GOOGLE_TEST_BASE_URL", " http://127.0.0.1:8080// ", "http://127.0.0.1:8080"},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        setenv(env, cases[i].value, 1);
        char *got = tangostd__google_base_url(cases[i].env_name);
        ASSERT_STR_EQ(got, cases[i].want);
        free(got);
    }
    unsetenv(env);
}

/* TestCheckClaimsMessages */
static void test_check_claims_messages(void) {
    char *past = unix_str(-60);
    struct { const char *name; size_t n; const char *k[5]; const char *v[5]; const char *want; } cases[] = {
        {"audience", 1, {"aud"}, {"x"}, "google: audience mismatch"},
        {"issuer", 1, {"iss"}, {"x"}, "google: unexpected issuer"},
        {"invalid exp", 1, {"exp"}, {"x"}, "google: invalid exp"},
        {"expired", 1, {"exp"}, {past}, "google: token expired"},
        {"unverified", 1, {"email-verified"}, {"false"}, "google: email not verified"},
        {"identity", 1, {"sub"}, {""}, "google: missing subject or email"},
        {"all wrong", 5, {"aud", "iss", "exp", "email-verified", "sub"}, {"x", "x", "x", "false", ""},
         "google: audience mismatch"},
        {"iss and later", 3, {"iss", "exp", "sub"}, {"x", past, ""}, "google: unexpected issuer"},
        {"invalid exp and later", 2, {"exp", "email-verified"}, {"x", "false"}, "google: invalid exp"},
        {"expired and later", 2, {"exp", "email"}, {past, "bad"}, "google: token expired"},
        {"unverified and identity", 2, {"email-verified", "email"}, {"no", "bad"}, "google: email not verified"},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        toulmin_value *vals[5];
        for (size_t j = 0; j < cases[i].n; j++) vals[j] = S(cases[i].v[j]);
        toulmin_value *info = valid_info_with(cases[i].n, cases[i].k, vals);
        toulmin_value *out = NULL;
        if (!err_is(tangostd__google_check_claims(info, TEST_CLIENT_ID, &out), cases[i].want)) {
            fprintf(stderr, "  case %s\n", cases[i].name);
            ASSERT_TRUE(false);
        }
        ASSERT_NULL(out);
        toulmin_value_release(info);
    }
    free(past);
    toulmin_value *info = valid_info(), *out = NULL;
    ASSERT_TRUE(err_is(tangostd__google_check_claims(info, "", &out), "google: client id is not configured"));
    toulmin_value_release(info);
    ASSERT_TRUE(err_is(tangostd__google_check_claims(NULL, TEST_CLIENT_ID, &out), "google: audience mismatch"));
}

static toulmin_status always_one(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, void *ud, double *v,
                                 void **ev) {
    (void)ctx, (void)specs, (void)n, (void)ud;
    *v = 1;
    *ev = NULL;
    return TOULMIN_OK;
}
static toulmin_graph *cyclic_graph(void) {
    toulmin_graph *g = toulmin_graph_create("cyclic");
    toulmin_rule *a = toulmin_graph_rule_verdict(g, always_one, NULL);
    toulmin_rule *b = toulmin_graph_counter_verdict(g, always_one, (void *)1);
    toulmin_rule_attacks(a, b);
    toulmin_rule_attacks(b, a);
    return g;
}

/* TestCheckClaims */
static void test_check_claims(void) {
    toulmin_value *info = valid_info(), *got = NULL;
    toulmin_error *e = tangostd__google_check_claims(info, TEST_CLIENT_ID, &got);
    ASSERT_NULL(e);
    toulmin_error_free(e);
    ASSERT_STR_EQ(mstr(got, "sub"), "1234567890");
    ASSERT_STR_EQ(mstr(got, "email"), "person@gmail.com");
    ASSERT_STR_EQ(mstr(got, "display-name"), "홍길동");
    toulmin_value_release(got);
    toulmin_value_release(info);

    info = info1("name", S("  "));
    e = tangostd__google_check_claims(info, TEST_CLIENT_ID, &got);
    ASSERT_TRUE(e == NULL && strcmp(mstr(got, "display-name"), "person") == 0);
    toulmin_error_free(e);
    toulmin_value_release(got);
    toulmin_value_release(info);

    info = info1("name", S_own(repeat("가", 150)));
    char *want = repeat("가", 100);
    e = tangostd__google_check_claims(info, TEST_CLIENT_ID, &got);
    ASSERT_TRUE(e == NULL && strcmp(mstr(got, "display-name"), want) == 0);
    toulmin_error_free(e);
    toulmin_value_release(got);
    toulmin_value_release(info);
    free(want);

    tangostd__google_claims_graph = cyclic_graph;
    info = valid_info();
    got = NULL;
    e = tangostd__google_check_claims(info, TEST_CLIENT_ID, &got);
    ASSERT_TRUE(e != NULL && got == NULL);
    toulmin_error_free(e);
    toulmin_value_release(info);
    tangostd__google_claims_graph = tangostd__google_new_claims_graph;
}

/* TestClaim */
static void test_claim(void) {
    toulmin_value *m = toulmin_value_map();
    toulmin_value_map_set(m, "sub", S("123"));
    toulmin_value_map_set(m, "exp", toulmin_value_int(9));
    ASSERT_STR_EQ(tangostd__google_claim(m, "sub"), "123");
    ASSERT_STR_EQ(tangostd__google_claim(m, "email"), "");
    ASSERT_STR_EQ(tangostd__google_claim(m, "exp"), "");
    ASSERT_STR_EQ(tangostd__google_claim(NULL, "sub"), "");
    toulmin_value_release(m);
}

static toulmin_context *ctx_with_info(const char *k, const char *v) {
    toulmin_context *ctx = new_ctx();
    toulmin_value *m = toulmin_value_map();
    if (k) toulmin_value_map_set(m, k, S(v));
    ctx->set(ctx, "tokeninfo", m);
    return ctx;
}

/* TestClaimsExp */
static void test_claims_exp(void) {
    static const struct { const char *exp; int64_t want; bool ok; } cases[] = {
        {"1700000000", 1700000000, true}, {" 42 ", 42, true}, {"soon", 0, false}, {NULL, 0, false}};
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        toulmin_context *ctx = ctx_with_info(cases[i].exp ? "exp" : NULL, cases[i].exp);
        int64_t exp = -1;
        bool ok = tangostd__google_claims_exp(ctx, &exp);
        ASSERT_TRUE(exp == cases[i].want && ok == cases[i].ok);
        toulmin_map_context_destroy(ctx);
    }
}

/* TestClaimsFact */
static void test_claims_fact(void) {
    toulmin_context *ctx = ctx_with_info("aud", "app");
    ASSERT_STR_EQ(tangostd__google_claims_fact(ctx, "aud"), "app");
    toulmin_map_context_destroy(ctx);
    ctx = new_ctx();
    ASSERT_STR_EQ(tangostd__google_claims_fact(ctx, "aud"), "");
    ctx->set(ctx, "tokeninfo", S("aud=app"));
    ASSERT_STR_EQ(tangostd__google_claims_fact(ctx, "aud"), "");
    toulmin_map_context_destroy(ctx);
}

/* TestClaimsGraph */
static void test_claims_graph(void) {
    ASSERT_TRUE(err_is(tangostd__google_first_rebuttal(NULL, 0), "google: claims rejected"));
    tangostd__google_claims_graph = cyclic_graph;
    toulmin_value *info = valid_info(), *got = NULL;
    toulmin_error *e = tangostd__google_check_claims(info, TEST_CLIENT_ID, &got);
    ASSERT_NOT_NULL(e);
    toulmin_error_free(e);
    toulmin_value_release(info);
    tangostd__google_claims_graph = tangostd__google_new_claims_graph;
}

/* TestCurrentClient */
static void test_current_client(void) {
    tangostd_google_client got;
    tangostd_google_init(NULL);
    ASSERT_FALSE(tangostd__google_current_client(&got)); /* Go: http.DefaultClient — C에는 없음 */
    tangostd_google_client c = {&fk, fake_get};
    tangostd_google_init(&c);
    ASSERT_TRUE(tangostd__google_current_client(&got) && got.self == c.self && got.get == c.get);
    tangostd_google_init(NULL);
}

static toulmin_error *fetch1(toulmin_context *ctx, toulmin_spec *s0, toulmin_spec *s1) {
    toulmin_spec *s[2] = {s0, s1};
    size_t n = s1 ? 2 : (s0 ? 1 : 0);
    toulmin_error *e = tangostd_google_fetch_tokeninfo(ctx, s, n, NULL);
    free_specs(s, n);
    return e;
}

/* TestFetchTokeninfoErrors */
static void test_fetch_tokeninfo_errors(void) {
    toulmin_context *ctx = new_ctx();
    fake_google(200, "{}");
    char *long_tok = repeat("a", 4095);
    char *long_jwt = tangostd__sprintf("%s.b.c", long_tok);
    const char *bad[] = {"", "abc", "a.b", "a.b.c.d", "a..c", "a.b.c&aud=x", "a.b.c#x", "a b.c.d", "가.나.다", long_jwt};
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++)
        ASSERT_TRUE(status_of(fetch1(ctx, in_str("id-token", bad[i]), NULL)) == 401);
    ASSERT_TRUE(fk.n_seen == 0);
    free(long_tok);
    free(long_jwt);
    fake_google(400, "{\"error\":\"invalid_token\"}");
    ASSERT_TRUE(status_of(fetch1(ctx, in_str("id-token", "a.b.c"), NULL)) == 401);
    fake_google(200, "not json");
    ASSERT_TRUE(status_of(fetch1(ctx, in_str("id-token", "a.b.c"), NULL)) == 401);
    fake_down();
    ASSERT_TRUE(status_of(fetch1(ctx, in_str("id-token", "a.b.c"), NULL)) == 401);
    setenv("TANGOSTD_GOOGLE_TEST_BASE", "http://[::1", 1);
    ASSERT_TRUE(status_of(fetch1(ctx, in_str("id-token", "a.b.c"), in_str("base-url-env", "TANGOSTD_GOOGLE_TEST_BASE"))) ==
                401);
    unsetenv("TANGOSTD_GOOGLE_TEST_BASE");
    fake_google(200, "{}");
    toulmin_error *e = fetch1(ctx, in_str("id-token", "a.b.c"), toulmin_out_spec("tokeninfo", NULL, 0));
    ASSERT_NOT_NULL(e);
    toulmin_error_free(e);
    /* 입력 오류는 상태 없는 보통 오류 */
    e = fetch1(ctx, NULL, NULL);
    ASSERT_TRUE(e != NULL && status_of(e) == 0);
    e = fetch1(ctx, in_str("id-token", "a.b.c"), in_int("base-url-env", 1));
    ASSERT_TRUE(e != NULL && status_of(e) == 0);
    fake_cleanup();
    toulmin_map_context_destroy(ctx);
}

/* TestFetchTokeninfo */
static void test_fetch_tokeninfo(void) {
    fake_google(200, "{\"iss\":\"https://accounts.google.com\",\"aud\":\"cid\",\"sub\":\"42\",\"email\":\"a@b.c\","
                     "\"email_verified\":\"true\",\"exp\":\"9999999999\",\"name\":\"A\"}");
    toulmin_context *ctx = new_ctx();
    toulmin_error *e = fetch1(ctx, in_str("id-token", "aaa.bbb-_.ccc"), out1("tokeninfo", "info"));
    ASSERT_NULL(e);
    toulmin_error_free(e);
    ASSERT_TRUE(fk.n_seen == 1);
    if (fk.n_seen >= 1) ASSERT_STR_EQ(fk.seen[0], "https://oauth2.googleapis.com/tokeninfo?id_token=aaa.bbb-_.ccc");
    const toulmin_value *m = ctx->get(ctx, "info");
    static const char *const want[][2] = {{"iss", "https://accounts.google.com"}, {"aud", "cid"}, {"sub", "42"},
                                          {"email", "a@b.c"}, {"email-verified", "true"}, {"exp", "9999999999"},
                                          {"name", "A"}};
    ASSERT_TRUE(toulmin_value_len(m) == 7);
    for (size_t i = 0; i < 7; i++) ASSERT_STR_EQ(mstr(m, want[i][0]), want[i][1]);

    setenv("TANGOSTD_GOOGLE_TEST_BASE", " http://127.0.0.1:9/ ", 1);
    toulmin_spec *s3[3] = {in_str("id-token", "a.b.c"), in_str("base-url-env", "TANGOSTD_GOOGLE_TEST_BASE"),
                           out1("tokeninfo", "info")};
    e = tangostd_google_fetch_tokeninfo(ctx, s3, 3, NULL);
    free_specs(s3, 3);
    ASSERT_NULL(e);
    toulmin_error_free(e);
    ASSERT_TRUE(fk.n_seen == 2 && strcmp(fk.seen[1], "http://127.0.0.1:9/tokeninfo?id_token=a.b.c") == 0);
    setenv("TANGOSTD_GOOGLE_TEST_BASE", "", 1);
    e = fetch1(ctx, in_str("id-token", "a.b.c"), in_str("base-url-env", "TANGOSTD_GOOGLE_TEST_BASE"));
    ASSERT_NULL(e);
    toulmin_error_free(e);
    ASSERT_TRUE(fk.n_seen == 3 && strncmp(fk.seen[2], "https://oauth2.googleapis.com/", 30) == 0);
    unsetenv("TANGOSTD_GOOGLE_TEST_BASE");
    fake_cleanup();
    toulmin_map_context_destroy(ctx);
}

/* TestFirstRebuttal */
static void test_first_rebuttal(void) {
    toulmin_value *first = toulmin_value_error(toulmin_errorf("first"));
    toulmin_value *second = toulmin_value_error(toulmin_errorf("second"));
    toulmin_value *text = S("text");
    ASSERT_TRUE(err_is(tangostd__google_first_rebuttal(NULL, 0), "google: claims rejected"));
    toulmin_trace_entry skipped[3] = {
        {.role = "rule", .activated = true, .evidence = first},
        {.role = "counter", .activated = false, .evidence = first},
        {.role = "counter", .activated = true, .evidence = text},
    };
    ASSERT_TRUE(err_is(tangostd__google_first_rebuttal(skipped, 3), "google: claims rejected"));
    toulmin_trace_entry act[3] = {
        {.role = "counter", .activated = false, .evidence = second},
        {.role = "counter", .activated = true, .evidence = first},
        {.role = "counter", .activated = true, .evidence = second},
    };
    ASSERT_TRUE(err_is(tangostd__google_first_rebuttal(act, 3), "first"));
    toulmin_value_release(first);
    toulmin_value_release(second);
    toulmin_value_release(text);
}

/* TestFuncs */
static void test_funcs(void) {
    toulmin_error *e = toulmin_registry_check(&tangostd_google_funcs, "src/google");
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    toulmin_error_free(e);
}

/* TestGetTokeninfo */
static void test_get_tokeninfo(void) {
    tangostd__google_tokeninfo info;
    toulmin_error *e = tangostd__google_get_tokeninfo("http://[::1", "a.b.c", &info);
    ASSERT_NOT_NULL(e);
    toulmin_error_free(e);
    fake_google(200, "{}");
    e = tangostd__google_get_tokeninfo("http://example.com", "a.b.c", &info);
    ASSERT_NOT_NULL(e);
    toulmin_error_free(e);
    ASSERT_TRUE(fk.n_seen == 0);
    fake_down();
    e = tangostd__google_get_tokeninfo(TANGOSTD__GOOGLE_DEFAULT_BASE_URL, "a.b.c", &info);
    ASSERT_NOT_NULL(e);
    toulmin_error_free(e);
    fake_google(400, "{\"error\":\"invalid_token\"}");
    e = tangostd__google_get_tokeninfo(TANGOSTD__GOOGLE_DEFAULT_BASE_URL, "a.b.c", &info);
    ASSERT_STR_EQ(e ? toulmin_error_message(e) : NULL, "google tokeninfo: status 400");
    toulmin_error_free(e);
    fake_google(200, "not json");
    e = tangostd__google_get_tokeninfo(TANGOSTD__GOOGLE_DEFAULT_BASE_URL, "a.b.c", &info);
    ASSERT_TRUE(e && strncmp(toulmin_error_message(e), "google tokeninfo: decode: ", 26) == 0);
    toulmin_error_free(e);
    fake_google(200, "{\"iss\":\"accounts.google.com\",\"aud\":\"app\",\"sub\":\"1\",\"email\":\"a@b.c\","
                     "\"email_verified\":\"true\",\"exp\":\"9\",\"name\":\"A\"}");
    e = tangostd__google_get_tokeninfo("http://127.0.0.1:9", "a.b.c", &info);
    ASSERT_NULL(e);
    toulmin_error_free(e);
    if (!e) {
        ASSERT_TRUE(strcmp(info.iss, "accounts.google.com") == 0 && strcmp(info.aud, "app") == 0 &&
                    strcmp(info.sub, "1") == 0 && strcmp(info.email, "a@b.c") == 0 &&
                    strcmp(info.email_verified, "true") == 0 && strcmp(info.exp, "9") == 0 &&
                    strcmp(info.name, "A") == 0);
        tangostd__google_tokeninfo_clear(&info);
    }
    ASSERT_TRUE(fk.n_seen == 1 && strcmp(fk.seen[0], "http://127.0.0.1:9/tokeninfo?id_token=a.b.c") == 0);
    fake_cleanup();
}

/* TestIdentityParts */
static void test_identity_parts(void) {
    char *a250 = repeat("a", 250), *s256 = repeat("1", 256);
    char *long_email = tangostd__sprintf("%s@x.com", a250);
    struct { const char *sub, *email, *want_sub, *want_email; long at; bool ok; } cases[] = {
        {" 123 ", " Person@Gmail.com ", "123", "person@gmail.com", 6, true},
        {" ", "a@b.c", "", "a@b.c", 1, false},
        {"1", "person", "1", "person", -1, false},
        {"1", "@b.c", "1", "@b.c", 0, false},
        {"1", "a@", "1", "a@", 1, false},
        {"1", long_email, "1", long_email, 250, false},
        {s256, "a@b.c", s256, "a@b.c", 1, false},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        char *sub = NULL, *email = NULL;
        long at = 0;
        bool ok = tangostd__google_identity_parts(cases[i].sub, cases[i].email, &sub, &email, &at);
        ASSERT_TRUE(ok == cases[i].ok && at == cases[i].at);
        ASSERT_STR_EQ(sub, cases[i].want_sub);
        ASSERT_STR_EQ(email, cases[i].want_email);
        free(sub);
        free(email);
    }
    free(a250);
    free(s256);
    free(long_email);
}

/* TestIsBase64URLPart */
static void test_is_base64url_part(void) {
    static const struct { const char *part; bool want; } cases[] = {
        {"", false}, {"AZaz09-_", true}, {"ab=", false}, {"a+b", false}, {"가", false}};
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++)
        ASSERT_TRUE(tangostd__google_is_base64url_part(cases[i].part, strlen(cases[i].part)) == cases[i].want);
}

/* TestIsJWTShape */
static void test_is_jwt_shape(void) {
    char *a = repeat("a", TANGOSTD__GOOGLE_MAX_TOKEN_LEN - 3);
    char *too_long = tangostd__sprintf("%s.b.c", a);
    const struct { const char *token; bool want; } cases[] = {
        {"aa.bb.cc", true}, {"", false},        {too_long, false}, {"a.b", false},
        {"a.b.c.d", false}, {"a..c", false},    {"a.b.c&x", false},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++)
        ASSERT_TRUE(tangostd__google_is_jwt_shape(cases[i].token) == cases[i].want);
    free(a);
    free(too_long);
}

/* 규칙 시험 공통: info의 한 클레임(k=NULL이면 빈 맵)으로 rule을 돌려 (v, 근거 메시지)를 확인 */
static void check_rule(toulmin_verdict_func rule, const char *k, const char *val, bool set_client, bool set_now,
                       double want, const char *msg) {
    toulmin_context *ctx = ctx_with_info(k, val);
    if (set_client) ctx->set(ctx, "client-id", S("app"));
    if (set_now) ctx->set(ctx, "now", toulmin_value_int(1000));
    double v = 0;
    void *ev = (void *)1;
    ASSERT_TRUE(rule(ctx, NULL, 0, NULL, &v, &ev) == TOULMIN_OK);
    ASSERT_TRUE(v == want);
    if (want == 1) {
        ASSERT_TRUE(toulmin_value_kind_of(ev) == TOULMIN_VALUE_ERROR &&
                    strcmp(toulmin_error_message(toulmin_value_as_error(ev)), msg) == 0);
    } else {
        ASSERT_NULL(ev);
    }
    if (ev != (void *)1) toulmin_value_release(ev);
    toulmin_map_context_destroy(ctx);
}

/* TestAudienceMismatch */
static void test_audience_mismatch(void) {
    toulmin_verdict_func r = tangostd__google_rule_table.audience_mismatch;
    const char *m = "google: audience mismatch";
    check_rule(r, "aud", "app", true, false, -1, m);
    check_rule(r, "aud", "other", true, false, 1, m);
    check_rule(r, NULL, NULL, true, false, 1, m);
}

/* TestEmailNotVerified */
static void test_email_not_verified(void) {
    toulmin_verdict_func r = tangostd__google_rule_table.email_not_verified;
    const char *m = "google: email not verified";
    check_rule(r, "email-verified", "true", false, false, -1, m);
    check_rule(r, "email-verified", "false", false, false, 1, m);
    check_rule(r, "email-verified", "TRUE", false, false, 1, m);
}

/* TestGoogleVouches */
static void test_google_vouches(void) {
    toulmin_context *ctx = new_ctx();
    double v = 0;
    void *ev = (void *)1;
    tangostd__google_rule_table.google_vouches(ctx, NULL, 0, NULL, &v, &ev);
    ASSERT_TRUE(v == 1 && ev == NULL);
    toulmin_map_context_destroy(ctx);
}

/* TestInvalidExp */
static void test_invalid_exp(void) {
    toulmin_verdict_func r = tangostd__google_rule_table.invalid_exp;
    const char *m = "google: invalid exp";
    check_rule(r, "exp", "1700000000", false, false, -1, m);
    check_rule(r, "exp", "tomorrow", false, false, 1, m);
    check_rule(r, NULL, NULL, false, false, 1, m);
}

/* TestMissingIdentity */
static void test_missing_identity(void) {
    toulmin_verdict_func r = tangostd__google_rule_table.missing_identity;
    const char *m = "google: missing subject or email";
    struct { const char *sub, *email; double want; } cases[] = {{"1", "a@b.c", -1}, {" ", "a@b.c", 1}, {"1", "a", 1}};
    for (size_t i = 0; i < 3; i++) {
        toulmin_context *ctx = new_ctx();
        toulmin_value *info = toulmin_value_map();
        toulmin_value_map_set(info, "sub", S(cases[i].sub));
        toulmin_value_map_set(info, "email", S(cases[i].email));
        ctx->set(ctx, "tokeninfo", info);
        double v = 0;
        void *ev = NULL;
        r(ctx, NULL, 0, NULL, &v, &ev);
        ASSERT_TRUE(v == cases[i].want);
        ASSERT_TRUE(cases[i].want == -1 ? ev == NULL
                                        : strcmp(toulmin_error_message(toulmin_value_as_error(ev)), m) == 0);
        toulmin_value_release(ev);
        toulmin_map_context_destroy(ctx);
    }
}

/* TestTokenExpired */
static void test_token_expired(void) {
    toulmin_verdict_func r = tangostd__google_rule_table.token_expired;
    const char *m = "google: token expired";
    check_rule(r, "exp", "1001", false, true, -1, m);
    check_rule(r, "exp", "x", false, true, -1, m);
    check_rule(r, "exp", "1000", false, true, 1, m);
    check_rule(r, "exp", "999", false, true, 1, m);
}

/* TestUnexpectedIssuer */
static void test_unexpected_issuer(void) {
    toulmin_verdict_func r = tangostd__google_rule_table.unexpected_issuer;
    const char *m = "google: unexpected issuer";
    check_rule(r, "iss", "accounts.google.com", false, false, -1, m);
    check_rule(r, "iss", "https://accounts.google.com", false, false, -1, m);
    check_rule(r, "iss", "http://accounts.google.com", false, false, 1, m);
    check_rule(r, "iss", "evil.example", false, false, 1, m);
}

/* TestValidateClaimsOutput */
static void test_validate_claims_output(void) {
    setenv("TANGOSTD_GOOGLE_TEST_CLIENT_ID", TEST_CLIENT_ID, 1);
    toulmin_value *g = NULL;
    toulmin_error *e = validate(valid_info(), &g);
    ASSERT_NULL(e);
    toulmin_error_free(e);
    ASSERT_TRUE(g && strcmp(mstr(g, "sub"), "1234567890") == 0 && strcmp(mstr(g, "email"), "person@gmail.com") == 0);
    toulmin_value_release(g);
    unsetenv("TANGOSTD_GOOGLE_TEST_CLIENT_ID");
}

/* TestValidateClaimsRejects */
static void test_validate_claims_rejects(void) {
    setenv("TANGOSTD_GOOGLE_TEST_CLIENT_ID", TEST_CLIENT_ID, 1);
    char *s256 = repeat("1", 256), *a250 = repeat("a", 250);
    char *long_email = tangostd__sprintf("%s@x.com", a250);
    toulmin_value *cases[] = {
        info1("aud", S("other.apps.googleusercontent.com")),
        info1("aud", S("")),
        info1("iss", S("https://evil.example")),
        info1("iss", S("http://accounts.google.com")),
        info1("exp", S_own(unix_str(-60))),
        info1("exp", S_own(unix_str(0))),
        info1("exp", S("tomorrow")),
        info1("exp", toulmin_value_int(9999999999LL)),
        info1("email-verified", S("false")),
        info1("email-verified", S("TRUE")),
        info1("sub", S(" ")),
        info1("sub", S(s256)),
        info1("email", NULL),
        info1("email", S("person")),
        info1("email", S("@gmail.com")),
        info1("email", S("person@")),
        info1("email", S(long_email)),
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        int st = status_of(validate(cases[i], NULL));
        if (st != 401) fprintf(stderr, "  reject case %zu: status %d\n", i, st);
        ASSERT_TRUE(st == 401);
    }
    free(s256);
    free(a250);
    free(long_email);
    setenv("TANGOSTD_GOOGLE_TEST_CLIENT_ID", "", 1);
    ASSERT_TRUE(status_of(validate(info1("aud", S("")), NULL)) == 401);
    unsetenv("TANGOSTD_GOOGLE_TEST_CLIENT_ID");

    toulmin_context *ctx = new_ctx();
    toulmin_spec *b1[1] = {in_str("client-id-env", "X")};
    toulmin_spec *b2[1] = {toulmin_in_spec_value("tokeninfo", valid_info())};
    toulmin_spec *b3[2] = {in_str("tokeninfo", "x"), in_str("client-id-env", "X")};
    toulmin_error *e = tangostd_google_validate_claims(ctx, b1, 1, NULL);
    ASSERT_TRUE(e != NULL && status_of(e) == 0);
    e = tangostd_google_validate_claims(ctx, b2, 1, NULL);
    ASSERT_TRUE(e != NULL && status_of(e) == 0);
    e = tangostd_google_validate_claims(ctx, b3, 2, NULL);
    ASSERT_TRUE(e != NULL && status_of(e) == 0);
    free_specs(b1, 1);
    free_specs(b2, 1);
    free_specs(b3, 2);
    toulmin_map_context_destroy(ctx);
}

/* TestValidateClaims */
static void test_validate_claims(void) {
    setenv("TANGOSTD_GOOGLE_TEST_CLIENT_ID", " " TEST_CLIENT_ID " ", 1);
    const char *isses[] = {"accounts.google.com", "https://accounts.google.com"};
    for (size_t i = 0; i < 2; i++) {
        toulmin_value *g = NULL;
        toulmin_error *e = validate(info1("iss", S(isses[i])), &g);
        ASSERT_NULL(e);
        toulmin_error_free(e);
        ASSERT_TRUE(g && strcmp(mstr(g, "sub"), "1234567890") == 0 && strcmp(mstr(g, "email"), "person@gmail.com") == 0 &&
                    strcmp(mstr(g, "display-name"), "홍길동") == 0);
        toulmin_value_release(g);
    }
    toulmin_value *g = NULL;
    toulmin_error *e = validate(info1("name", S("  ")), &g);
    ASSERT_TRUE(e == NULL && g && strcmp(mstr(g, "display-name"), "person") == 0);
    toulmin_error_free(e);
    toulmin_value_release(g);
    g = NULL;
    e = validate(info1("name", S_own(repeat("가", 150))), &g);
    char *want = repeat("가", 100);
    ASSERT_TRUE(e == NULL && g && strcmp(mstr(g, "display-name"), want) == 0);
    free(want);
    toulmin_error_free(e);
    toulmin_value_release(g);
    unsetenv("TANGOSTD_GOOGLE_TEST_CLIENT_ID");
}

void run_tests(void) {
    test_allowed_tokeninfo_url();
    test_base_url();
    test_check_claims_messages();
    test_check_claims();
    test_claim();
    test_claims_exp();
    test_claims_fact();
    test_claims_graph();
    test_current_client();
    test_fetch_tokeninfo_errors();
    test_fetch_tokeninfo();
    test_first_rebuttal();
    test_funcs();
    test_get_tokeninfo();
    test_identity_parts();
    test_is_base64url_part();
    test_is_jwt_shape();
    test_audience_mismatch();
    test_email_not_verified();
    test_google_vouches();
    test_invalid_exp();
    test_missing_identity();
    test_token_expired();
    test_unexpected_issuer();
    test_validate_claims_output();
    test_validate_claims_rejects();
    test_validate_claims();
}
