#define _POSIX_C_SOURCE 200809L
#include <tangstd/errors.h>
#include <tangstd/google.h>

#include <stdlib.h>
#include <string.h>

#include "../../src/google/google_internal.h"
#include "../../src/internal/internal.h"
#include "test.h"

/* Go google 패키지 시험(*_test.go) 대응. HTTP는 가짜 클라이언트(fakeGoogle)로만 한다. */

#define TEST_CLIENT_ID "test-client.apps.googleusercontent.com"

/* --- 도우미 --- */

static tangine_spec *in_str(const char *name, const char *v) { return tangine_in_spec_value(name, tangine_value_string(v)); }
static tangine_spec *in_int(const char *name, int64_t v) { return tangine_in_spec_value(name, tangine_value_int(v)); }
static tangine_spec *out1(const char *name, const char *p0) {
    const char *p[1] = {p0};
    return tangine_out_spec(name, p, 1);
}
static void free_specs(tangine_spec **s, size_t n) {
    for (size_t i = 0; i < n; i++) tangine_spec_free(s[i]);
}
static tangine_context *new_ctx(void) {
    tangine_context *ctx = tangine_map_context_create();
    tangine_map_context_set_value_destructor(ctx, tangine_value_release);
    return ctx;
}
static char *repeat(const char *s, size_t n) {
    size_t l = strlen(s);
    char *out = malloc(l * n + 1);
    for (size_t i = 0; i < n; i++) memcpy(out + i * l, s, l);
    out[l * n] = '\0';
    return out;
}
static char *unix_str(int64_t delta) { return tangstd__sprintf("%lld", (long long)(tangstd__now() / 1000000000 + delta)); }

/* statusOf: ServiceError면 그 상태, 아니면 0. 오류는 놓는다. */
static int status_of(tangine_error *e) {
    tangstd_service_error *se = tangstd_errors_as_service_error(e);
    int s = se ? se->status : 0;
    tangine_error_free(e);
    return s;
}
static bool err_is(tangine_error *e, const char *msg) {
    bool ok = e && strcmp(tangine_error_message(e), msg) == 0;
    if (!ok) fprintf(stderr, "  got %s, want %s\n", e ? tangine_error_message(e) : "<nil>", msg);
    tangine_error_free(e);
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

static tangine_error *fake_get(void *self, const char *url, double timeout, int *status, char **body, size_t *len) {
    fake *f = self;
    (void)timeout;
    *body = NULL;
    *len = 0;
    if (f->down) return tangine_errorf("down");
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
    tangstd_google_client c = {&fk, fake_get};
    tangstd_google_init(&c);
}
static void fake_down(void) {
    fake_reset();
    fk.down = true;
    tangstd_google_client c = {&fk, fake_get};
    tangstd_google_init(&c);
}
static void fake_cleanup(void) {
    fake_reset();
    tangstd_google_init(NULL);
}

/* validInfo + 바꿀 값(keys[i] → vals[i]; vals[i] == NULL이면 키를 뺀다, 값은 가져간다) */
static tangine_value *valid_info_with(size_t n, const char *const *keys, tangine_value **vals) {
    char *exp = unix_str(3600);
    const char *dk[] = {"iss", "aud", "sub", "email", "email-verified", "exp", "name"};
    const char *dv[] = {"https://accounts.google.com", TEST_CLIENT_ID, "1234567890", "Person@Gmail.com", "true", exp,
                        "홍길동"};
    tangine_value *m = tangine_value_map();
    for (size_t i = 0; i < 7; i++) {
        bool over = false;
        for (size_t j = 0; j < n; j++) over = over || strcmp(keys[j], dk[i]) == 0;
        if (!over) tangine_value_map_set(m, dk[i], tangine_value_string(dv[i]));
    }
    for (size_t j = 0; j < n; j++)
        if (vals[j]) tangine_value_map_set(m, keys[j], vals[j]);
    free(exp);
    return m;
}
static tangine_value *valid_info(void) { return valid_info_with(0, NULL, NULL); }
static tangine_value *info1(const char *k, tangine_value *v) { return valid_info_with(1, &k, &v); }
static tangine_value *S(const char *s) { return tangine_value_string(s); }
static tangine_value *S_own(char *s) {
    tangine_value *v = tangine_value_string(s);
    free(s);
    return v;
}

static const char *mstr(const tangine_value *m, const char *k) { return tangstd__google_claim(m, k); }

/* validate: ValidateClaims(tokeninfo=info, client-id-env, out google → g). info는 가져간다. *out은 g(호출자 release) */
static tangine_error *validate(tangine_value *info, tangine_value **out) {
    tangine_context *ctx = new_ctx();
    tangine_spec *s[3] = {tangine_in_spec_value("tokeninfo", info), in_str("client-id-env", "TANGSTD_GOOGLE_TEST_CLIENT_ID"),
                          out1("google", "g")};
    tangine_error *e = tangstd_google_validate_claims(ctx, s, 3, NULL);
    if (out) {
        tangine_value *g = ctx->get(ctx, "g");
        *out = tangine_value_kind_of(g) == TANGINE_VALUE_MAP ? tangine_value_retain(g) : NULL;
    }
    free_specs(s, 3);
    tangine_map_context_destroy(ctx);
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
        char *u = tangstd__sprintf("%s/tokeninfo", cases[i].base);
        bool got = tangstd__google_allowed_tokeninfo_url(u, NULL);
        if (got != cases[i].ok) fprintf(stderr, "  allowedTokeninfoURL(%s) = %d\n", cases[i].base, got);
        ASSERT_TRUE(got == cases[i].ok);
        free(u);
    }
    tangine_context *ctx = new_ctx();
    tangine_spec *s[3] = {in_str("id-token", "a.b.c"), in_str("base-url-env", "TANGSTD_GOOGLE_TEST_BASE"),
                          out1("tokeninfo", "info")};
    fake_google(200, "{\"aud\":\"x\"}");
    setenv("TANGSTD_GOOGLE_TEST_BASE", "http://attacker.test", 1);
    ASSERT_TRUE(status_of(tangstd_google_fetch_tokeninfo(ctx, s, 3, NULL)) == 401 && fk.n_seen == 0);
    setenv("TANGSTD_GOOGLE_TEST_BASE", "http://127.0.0.1:9", 1);
    tangine_error *e = tangstd_google_fetch_tokeninfo(ctx, s, 3, NULL);
    ASSERT_TRUE(e == NULL && fk.n_seen == 1);
    tangine_error_free(e);
    fake_google(302, "{\"aud\":\"x\"}");
    ASSERT_TRUE(status_of(tangstd_google_fetch_tokeninfo(ctx, s, 3, NULL)) == 401);
    char *as = repeat("a", TANGSTD__GOOGLE_MAX_BODY_LEN);
    char *big = tangstd__sprintf("{\"name\":\"%s\"}", as);
    fake_google(200, big);
    ASSERT_TRUE(status_of(tangstd_google_fetch_tokeninfo(ctx, s, 3, NULL)) == 401);
    fake_cleanup();
    free(as);
    free(big);
    unsetenv("TANGSTD_GOOGLE_TEST_BASE");
    free_specs(s, 3);
    tangine_map_context_destroy(ctx);
}

/* TestBaseURL */
static void test_base_url(void) {
    const char *env = "TANGSTD_GOOGLE_TEST_BASE_URL";
    static const struct { const char *env_name, *value, *want; } cases[] = {
        {"", "", TANGSTD__GOOGLE_DEFAULT_BASE_URL},
        {"TANGSTD_GOOGLE_TEST_BASE_URL", "  ", TANGSTD__GOOGLE_DEFAULT_BASE_URL},
        {"TANGSTD_GOOGLE_TEST_BASE_URL", " http://127.0.0.1:8080// ", "http://127.0.0.1:8080"},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        setenv(env, cases[i].value, 1);
        char *got = tangstd__google_base_url(cases[i].env_name);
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
        tangine_value *vals[5];
        for (size_t j = 0; j < cases[i].n; j++) vals[j] = S(cases[i].v[j]);
        tangine_value *info = valid_info_with(cases[i].n, cases[i].k, vals);
        tangine_value *out = NULL;
        if (!err_is(tangstd__google_check_claims(info, TEST_CLIENT_ID, &out), cases[i].want)) {
            fprintf(stderr, "  case %s\n", cases[i].name);
            ASSERT_TRUE(false);
        }
        ASSERT_NULL(out);
        tangine_value_release(info);
    }
    free(past);
    tangine_value *info = valid_info(), *out = NULL;
    ASSERT_TRUE(err_is(tangstd__google_check_claims(info, "", &out), "google: client id is not configured"));
    tangine_value_release(info);
    ASSERT_TRUE(err_is(tangstd__google_check_claims(NULL, TEST_CLIENT_ID, &out), "google: audience mismatch"));
}

static tangine_status always_one(tangine_context *ctx, tangine_spec *const *specs, size_t n, void *ud, double *v,
                                 void **ev) {
    (void)ctx, (void)specs, (void)n, (void)ud;
    *v = 1;
    *ev = NULL;
    return TANGINE_OK;
}
static tangine_graph *cyclic_graph(void) {
    tangine_graph *g = tangine_graph_create("cyclic");
    tangine_rule *a = tangine_graph_rule_verdict(g, always_one, NULL);
    tangine_rule *b = tangine_graph_counter_verdict(g, always_one, (void *)1);
    tangine_rule_attacks(a, b);
    tangine_rule_attacks(b, a);
    return g;
}

/* TestCheckClaims */
static void test_check_claims(void) {
    tangine_value *info = valid_info(), *got = NULL;
    tangine_error *e = tangstd__google_check_claims(info, TEST_CLIENT_ID, &got);
    ASSERT_NULL(e);
    tangine_error_free(e);
    ASSERT_STR_EQ(mstr(got, "sub"), "1234567890");
    ASSERT_STR_EQ(mstr(got, "email"), "person@gmail.com");
    ASSERT_STR_EQ(mstr(got, "display-name"), "홍길동");
    tangine_value_release(got);
    tangine_value_release(info);

    info = info1("name", S("  "));
    e = tangstd__google_check_claims(info, TEST_CLIENT_ID, &got);
    ASSERT_TRUE(e == NULL && strcmp(mstr(got, "display-name"), "person") == 0);
    tangine_error_free(e);
    tangine_value_release(got);
    tangine_value_release(info);

    info = info1("name", S_own(repeat("가", 150)));
    char *want = repeat("가", 100);
    e = tangstd__google_check_claims(info, TEST_CLIENT_ID, &got);
    ASSERT_TRUE(e == NULL && strcmp(mstr(got, "display-name"), want) == 0);
    tangine_error_free(e);
    tangine_value_release(got);
    tangine_value_release(info);
    free(want);

    tangstd__google_claims_graph = cyclic_graph;
    info = valid_info();
    got = NULL;
    e = tangstd__google_check_claims(info, TEST_CLIENT_ID, &got);
    ASSERT_TRUE(e != NULL && got == NULL);
    tangine_error_free(e);
    tangine_value_release(info);
    tangstd__google_claims_graph = tangstd__google_new_claims_graph;
}

/* TestClaim */
static void test_claim(void) {
    tangine_value *m = tangine_value_map();
    tangine_value_map_set(m, "sub", S("123"));
    tangine_value_map_set(m, "exp", tangine_value_int(9));
    ASSERT_STR_EQ(tangstd__google_claim(m, "sub"), "123");
    ASSERT_STR_EQ(tangstd__google_claim(m, "email"), "");
    ASSERT_STR_EQ(tangstd__google_claim(m, "exp"), "");
    ASSERT_STR_EQ(tangstd__google_claim(NULL, "sub"), "");
    tangine_value_release(m);
}

static tangine_context *ctx_with_info(const char *k, const char *v) {
    tangine_context *ctx = new_ctx();
    tangine_value *m = tangine_value_map();
    if (k) tangine_value_map_set(m, k, S(v));
    ctx->set(ctx, "tokeninfo", m);
    return ctx;
}

/* TestClaimsExp */
static void test_claims_exp(void) {
    static const struct { const char *exp; int64_t want; bool ok; } cases[] = {
        {"1700000000", 1700000000, true}, {" 42 ", 42, true}, {"soon", 0, false}, {NULL, 0, false}};
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        tangine_context *ctx = ctx_with_info(cases[i].exp ? "exp" : NULL, cases[i].exp);
        int64_t exp = -1;
        bool ok = tangstd__google_claims_exp(ctx, &exp);
        ASSERT_TRUE(exp == cases[i].want && ok == cases[i].ok);
        tangine_map_context_destroy(ctx);
    }
}

/* TestClaimsFact */
static void test_claims_fact(void) {
    tangine_context *ctx = ctx_with_info("aud", "app");
    ASSERT_STR_EQ(tangstd__google_claims_fact(ctx, "aud"), "app");
    tangine_map_context_destroy(ctx);
    ctx = new_ctx();
    ASSERT_STR_EQ(tangstd__google_claims_fact(ctx, "aud"), "");
    ctx->set(ctx, "tokeninfo", S("aud=app"));
    ASSERT_STR_EQ(tangstd__google_claims_fact(ctx, "aud"), "");
    tangine_map_context_destroy(ctx);
}

/* TestClaimsGraph */
static void test_claims_graph(void) {
    ASSERT_TRUE(err_is(tangstd__google_first_rebuttal(NULL, 0), "google: claims rejected"));
    tangstd__google_claims_graph = cyclic_graph;
    tangine_value *info = valid_info(), *got = NULL;
    tangine_error *e = tangstd__google_check_claims(info, TEST_CLIENT_ID, &got);
    ASSERT_NOT_NULL(e);
    tangine_error_free(e);
    tangine_value_release(info);
    tangstd__google_claims_graph = tangstd__google_new_claims_graph;
}

/* TestCurrentClient */
static void test_current_client(void) {
    tangstd_google_client got;
    tangstd_google_init(NULL);
    ASSERT_FALSE(tangstd__google_current_client(&got)); /* Go: http.DefaultClient — C에는 없음 */
    tangstd_google_client c = {&fk, fake_get};
    tangstd_google_init(&c);
    ASSERT_TRUE(tangstd__google_current_client(&got) && got.self == c.self && got.get == c.get);
    tangstd_google_init(NULL);
}

static tangine_error *fetch1(tangine_context *ctx, tangine_spec *s0, tangine_spec *s1) {
    tangine_spec *s[2] = {s0, s1};
    size_t n = s1 ? 2 : (s0 ? 1 : 0);
    tangine_error *e = tangstd_google_fetch_tokeninfo(ctx, s, n, NULL);
    free_specs(s, n);
    return e;
}

/* TestFetchTokeninfoErrors */
static void test_fetch_tokeninfo_errors(void) {
    tangine_context *ctx = new_ctx();
    fake_google(200, "{}");
    char *long_tok = repeat("a", 4095);
    char *long_jwt = tangstd__sprintf("%s.b.c", long_tok);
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
    setenv("TANGSTD_GOOGLE_TEST_BASE", "http://[::1", 1);
    ASSERT_TRUE(status_of(fetch1(ctx, in_str("id-token", "a.b.c"), in_str("base-url-env", "TANGSTD_GOOGLE_TEST_BASE"))) ==
                401);
    unsetenv("TANGSTD_GOOGLE_TEST_BASE");
    fake_google(200, "{}");
    tangine_error *e = fetch1(ctx, in_str("id-token", "a.b.c"), tangine_out_spec("tokeninfo", NULL, 0));
    ASSERT_NOT_NULL(e);
    tangine_error_free(e);
    /* 입력 오류는 상태 없는 보통 오류 */
    e = fetch1(ctx, NULL, NULL);
    ASSERT_TRUE(e != NULL && status_of(e) == 0);
    e = fetch1(ctx, in_str("id-token", "a.b.c"), in_int("base-url-env", 1));
    ASSERT_TRUE(e != NULL && status_of(e) == 0);
    fake_cleanup();
    tangine_map_context_destroy(ctx);
}

/* TestFetchTokeninfo */
static void test_fetch_tokeninfo(void) {
    fake_google(200, "{\"iss\":\"https://accounts.google.com\",\"aud\":\"cid\",\"sub\":\"42\",\"email\":\"a@b.c\","
                     "\"email_verified\":\"true\",\"exp\":\"9999999999\",\"name\":\"A\"}");
    tangine_context *ctx = new_ctx();
    tangine_error *e = fetch1(ctx, in_str("id-token", "aaa.bbb-_.ccc"), out1("tokeninfo", "info"));
    ASSERT_NULL(e);
    tangine_error_free(e);
    ASSERT_TRUE(fk.n_seen == 1);
    if (fk.n_seen >= 1) ASSERT_STR_EQ(fk.seen[0], "https://oauth2.googleapis.com/tokeninfo?id_token=aaa.bbb-_.ccc");
    const tangine_value *m = ctx->get(ctx, "info");
    static const char *const want[][2] = {{"iss", "https://accounts.google.com"}, {"aud", "cid"}, {"sub", "42"},
                                          {"email", "a@b.c"}, {"email-verified", "true"}, {"exp", "9999999999"},
                                          {"name", "A"}};
    ASSERT_TRUE(tangine_value_len(m) == 7);
    for (size_t i = 0; i < 7; i++) ASSERT_STR_EQ(mstr(m, want[i][0]), want[i][1]);

    setenv("TANGSTD_GOOGLE_TEST_BASE", " http://127.0.0.1:9/ ", 1);
    tangine_spec *s3[3] = {in_str("id-token", "a.b.c"), in_str("base-url-env", "TANGSTD_GOOGLE_TEST_BASE"),
                           out1("tokeninfo", "info")};
    e = tangstd_google_fetch_tokeninfo(ctx, s3, 3, NULL);
    free_specs(s3, 3);
    ASSERT_NULL(e);
    tangine_error_free(e);
    ASSERT_TRUE(fk.n_seen == 2 && strcmp(fk.seen[1], "http://127.0.0.1:9/tokeninfo?id_token=a.b.c") == 0);
    setenv("TANGSTD_GOOGLE_TEST_BASE", "", 1);
    e = fetch1(ctx, in_str("id-token", "a.b.c"), in_str("base-url-env", "TANGSTD_GOOGLE_TEST_BASE"));
    ASSERT_NULL(e);
    tangine_error_free(e);
    ASSERT_TRUE(fk.n_seen == 3 && strncmp(fk.seen[2], "https://oauth2.googleapis.com/", 30) == 0);
    unsetenv("TANGSTD_GOOGLE_TEST_BASE");
    fake_cleanup();
    tangine_map_context_destroy(ctx);
}

/* TestFirstRebuttal */
static void test_first_rebuttal(void) {
    tangine_value *first = tangine_value_error(tangine_errorf("first"));
    tangine_value *second = tangine_value_error(tangine_errorf("second"));
    tangine_value *text = S("text");
    ASSERT_TRUE(err_is(tangstd__google_first_rebuttal(NULL, 0), "google: claims rejected"));
    tangine_trace_entry skipped[3] = {
        {.role = "rule", .activated = true, .evidence = first},
        {.role = "counter", .activated = false, .evidence = first},
        {.role = "counter", .activated = true, .evidence = text},
    };
    ASSERT_TRUE(err_is(tangstd__google_first_rebuttal(skipped, 3), "google: claims rejected"));
    tangine_trace_entry act[3] = {
        {.role = "counter", .activated = false, .evidence = second},
        {.role = "counter", .activated = true, .evidence = first},
        {.role = "counter", .activated = true, .evidence = second},
    };
    ASSERT_TRUE(err_is(tangstd__google_first_rebuttal(act, 3), "first"));
    tangine_value_release(first);
    tangine_value_release(second);
    tangine_value_release(text);
}

/* TestFuncs */
static void test_funcs(void) {
    tangine_error *e = tangine_registry_check(&tangstd_google_funcs, "src/google");
    if (e) fprintf(stderr, "%s\n", tangine_error_message(e));
    ASSERT_NULL(e);
    tangine_error_free(e);
}

/* TestGetTokeninfo */
static void test_get_tokeninfo(void) {
    tangstd__google_tokeninfo info;
    tangine_error *e = tangstd__google_get_tokeninfo("http://[::1", "a.b.c", &info);
    ASSERT_NOT_NULL(e);
    tangine_error_free(e);
    fake_google(200, "{}");
    e = tangstd__google_get_tokeninfo("http://example.com", "a.b.c", &info);
    ASSERT_NOT_NULL(e);
    tangine_error_free(e);
    ASSERT_TRUE(fk.n_seen == 0);
    fake_down();
    e = tangstd__google_get_tokeninfo(TANGSTD__GOOGLE_DEFAULT_BASE_URL, "a.b.c", &info);
    ASSERT_NOT_NULL(e);
    tangine_error_free(e);
    fake_google(400, "{\"error\":\"invalid_token\"}");
    e = tangstd__google_get_tokeninfo(TANGSTD__GOOGLE_DEFAULT_BASE_URL, "a.b.c", &info);
    ASSERT_STR_EQ(e ? tangine_error_message(e) : NULL, "google tokeninfo: status 400");
    tangine_error_free(e);
    fake_google(200, "not json");
    e = tangstd__google_get_tokeninfo(TANGSTD__GOOGLE_DEFAULT_BASE_URL, "a.b.c", &info);
    ASSERT_TRUE(e && strncmp(tangine_error_message(e), "google tokeninfo: decode: ", 26) == 0);
    tangine_error_free(e);
    fake_google(200, "{\"iss\":\"accounts.google.com\",\"aud\":\"app\",\"sub\":\"1\",\"email\":\"a@b.c\","
                     "\"email_verified\":\"true\",\"exp\":\"9\",\"name\":\"A\"}");
    e = tangstd__google_get_tokeninfo("http://127.0.0.1:9", "a.b.c", &info);
    ASSERT_NULL(e);
    tangine_error_free(e);
    if (!e) {
        ASSERT_TRUE(strcmp(info.iss, "accounts.google.com") == 0 && strcmp(info.aud, "app") == 0 &&
                    strcmp(info.sub, "1") == 0 && strcmp(info.email, "a@b.c") == 0 &&
                    strcmp(info.email_verified, "true") == 0 && strcmp(info.exp, "9") == 0 &&
                    strcmp(info.name, "A") == 0);
        tangstd__google_tokeninfo_clear(&info);
    }
    ASSERT_TRUE(fk.n_seen == 1 && strcmp(fk.seen[0], "http://127.0.0.1:9/tokeninfo?id_token=a.b.c") == 0);
    fake_cleanup();
}

/* TestIdentityParts */
static void test_identity_parts(void) {
    char *a250 = repeat("a", 250), *s256 = repeat("1", 256);
    char *long_email = tangstd__sprintf("%s@x.com", a250);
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
        bool ok = tangstd__google_identity_parts(cases[i].sub, cases[i].email, &sub, &email, &at);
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
        ASSERT_TRUE(tangstd__google_is_base64url_part(cases[i].part, strlen(cases[i].part)) == cases[i].want);
}

/* TestIsJWTShape */
static void test_is_jwt_shape(void) {
    char *a = repeat("a", TANGSTD__GOOGLE_MAX_TOKEN_LEN - 3);
    char *too_long = tangstd__sprintf("%s.b.c", a);
    const struct { const char *token; bool want; } cases[] = {
        {"aa.bb.cc", true}, {"", false},        {too_long, false}, {"a.b", false},
        {"a.b.c.d", false}, {"a..c", false},    {"a.b.c&x", false},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++)
        ASSERT_TRUE(tangstd__google_is_jwt_shape(cases[i].token) == cases[i].want);
    free(a);
    free(too_long);
}

/* 규칙 시험 공통: info의 한 클레임(k=NULL이면 빈 맵)으로 rule을 돌려 (v, 근거 메시지)를 확인 */
static void check_rule(tangine_verdict_func rule, const char *k, const char *val, bool set_client, bool set_now,
                       double want, const char *msg) {
    tangine_context *ctx = ctx_with_info(k, val);
    if (set_client) ctx->set(ctx, "client-id", S("app"));
    if (set_now) ctx->set(ctx, "now", tangine_value_int(1000));
    double v = 0;
    void *ev = (void *)1;
    ASSERT_TRUE(rule(ctx, NULL, 0, NULL, &v, &ev) == TANGINE_OK);
    ASSERT_TRUE(v == want);
    if (want == 1) {
        ASSERT_TRUE(tangine_value_kind_of(ev) == TANGINE_VALUE_ERROR &&
                    strcmp(tangine_error_message(tangine_value_as_error(ev)), msg) == 0);
    } else {
        ASSERT_NULL(ev);
    }
    if (ev != (void *)1) tangine_value_release(ev);
    tangine_map_context_destroy(ctx);
}

/* TestAudienceMismatch */
static void test_audience_mismatch(void) {
    tangine_verdict_func r = tangstd__google_rule_table.audience_mismatch;
    const char *m = "google: audience mismatch";
    check_rule(r, "aud", "app", true, false, -1, m);
    check_rule(r, "aud", "other", true, false, 1, m);
    check_rule(r, NULL, NULL, true, false, 1, m);
}

/* TestEmailNotVerified */
static void test_email_not_verified(void) {
    tangine_verdict_func r = tangstd__google_rule_table.email_not_verified;
    const char *m = "google: email not verified";
    check_rule(r, "email-verified", "true", false, false, -1, m);
    check_rule(r, "email-verified", "false", false, false, 1, m);
    check_rule(r, "email-verified", "TRUE", false, false, 1, m);
}

/* TestGoogleVouches */
static void test_google_vouches(void) {
    tangine_context *ctx = new_ctx();
    double v = 0;
    void *ev = (void *)1;
    tangstd__google_rule_table.google_vouches(ctx, NULL, 0, NULL, &v, &ev);
    ASSERT_TRUE(v == 1 && ev == NULL);
    tangine_map_context_destroy(ctx);
}

/* TestInvalidExp */
static void test_invalid_exp(void) {
    tangine_verdict_func r = tangstd__google_rule_table.invalid_exp;
    const char *m = "google: invalid exp";
    check_rule(r, "exp", "1700000000", false, false, -1, m);
    check_rule(r, "exp", "tomorrow", false, false, 1, m);
    check_rule(r, NULL, NULL, false, false, 1, m);
}

/* TestMissingIdentity */
static void test_missing_identity(void) {
    tangine_verdict_func r = tangstd__google_rule_table.missing_identity;
    const char *m = "google: missing subject or email";
    struct { const char *sub, *email; double want; } cases[] = {{"1", "a@b.c", -1}, {" ", "a@b.c", 1}, {"1", "a", 1}};
    for (size_t i = 0; i < 3; i++) {
        tangine_context *ctx = new_ctx();
        tangine_value *info = tangine_value_map();
        tangine_value_map_set(info, "sub", S(cases[i].sub));
        tangine_value_map_set(info, "email", S(cases[i].email));
        ctx->set(ctx, "tokeninfo", info);
        double v = 0;
        void *ev = NULL;
        r(ctx, NULL, 0, NULL, &v, &ev);
        ASSERT_TRUE(v == cases[i].want);
        ASSERT_TRUE(cases[i].want == -1 ? ev == NULL
                                        : strcmp(tangine_error_message(tangine_value_as_error(ev)), m) == 0);
        tangine_value_release(ev);
        tangine_map_context_destroy(ctx);
    }
}

/* TestTokenExpired */
static void test_token_expired(void) {
    tangine_verdict_func r = tangstd__google_rule_table.token_expired;
    const char *m = "google: token expired";
    check_rule(r, "exp", "1001", false, true, -1, m);
    check_rule(r, "exp", "x", false, true, -1, m);
    check_rule(r, "exp", "1000", false, true, 1, m);
    check_rule(r, "exp", "999", false, true, 1, m);
}

/* TestUnexpectedIssuer */
static void test_unexpected_issuer(void) {
    tangine_verdict_func r = tangstd__google_rule_table.unexpected_issuer;
    const char *m = "google: unexpected issuer";
    check_rule(r, "iss", "accounts.google.com", false, false, -1, m);
    check_rule(r, "iss", "https://accounts.google.com", false, false, -1, m);
    check_rule(r, "iss", "http://accounts.google.com", false, false, 1, m);
    check_rule(r, "iss", "evil.example", false, false, 1, m);
}

/* TestValidateClaimsOutput */
static void test_validate_claims_output(void) {
    setenv("TANGSTD_GOOGLE_TEST_CLIENT_ID", TEST_CLIENT_ID, 1);
    tangine_value *g = NULL;
    tangine_error *e = validate(valid_info(), &g);
    ASSERT_NULL(e);
    tangine_error_free(e);
    ASSERT_TRUE(g && strcmp(mstr(g, "sub"), "1234567890") == 0 && strcmp(mstr(g, "email"), "person@gmail.com") == 0);
    tangine_value_release(g);
    unsetenv("TANGSTD_GOOGLE_TEST_CLIENT_ID");
}

/* TestValidateClaimsRejects */
static void test_validate_claims_rejects(void) {
    setenv("TANGSTD_GOOGLE_TEST_CLIENT_ID", TEST_CLIENT_ID, 1);
    char *s256 = repeat("1", 256), *a250 = repeat("a", 250);
    char *long_email = tangstd__sprintf("%s@x.com", a250);
    tangine_value *cases[] = {
        info1("aud", S("other.apps.googleusercontent.com")),
        info1("aud", S("")),
        info1("iss", S("https://evil.example")),
        info1("iss", S("http://accounts.google.com")),
        info1("exp", S_own(unix_str(-60))),
        info1("exp", S_own(unix_str(0))),
        info1("exp", S("tomorrow")),
        info1("exp", tangine_value_int(9999999999LL)),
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
    setenv("TANGSTD_GOOGLE_TEST_CLIENT_ID", "", 1);
    ASSERT_TRUE(status_of(validate(info1("aud", S("")), NULL)) == 401);
    unsetenv("TANGSTD_GOOGLE_TEST_CLIENT_ID");

    tangine_context *ctx = new_ctx();
    tangine_spec *b1[1] = {in_str("client-id-env", "X")};
    tangine_spec *b2[1] = {tangine_in_spec_value("tokeninfo", valid_info())};
    tangine_spec *b3[2] = {in_str("tokeninfo", "x"), in_str("client-id-env", "X")};
    tangine_error *e = tangstd_google_validate_claims(ctx, b1, 1, NULL);
    ASSERT_TRUE(e != NULL && status_of(e) == 0);
    e = tangstd_google_validate_claims(ctx, b2, 1, NULL);
    ASSERT_TRUE(e != NULL && status_of(e) == 0);
    e = tangstd_google_validate_claims(ctx, b3, 2, NULL);
    ASSERT_TRUE(e != NULL && status_of(e) == 0);
    free_specs(b1, 1);
    free_specs(b2, 1);
    free_specs(b3, 2);
    tangine_map_context_destroy(ctx);
}

/* TestValidateClaims */
static void test_validate_claims(void) {
    setenv("TANGSTD_GOOGLE_TEST_CLIENT_ID", " " TEST_CLIENT_ID " ", 1);
    const char *isses[] = {"accounts.google.com", "https://accounts.google.com"};
    for (size_t i = 0; i < 2; i++) {
        tangine_value *g = NULL;
        tangine_error *e = validate(info1("iss", S(isses[i])), &g);
        ASSERT_NULL(e);
        tangine_error_free(e);
        ASSERT_TRUE(g && strcmp(mstr(g, "sub"), "1234567890") == 0 && strcmp(mstr(g, "email"), "person@gmail.com") == 0 &&
                    strcmp(mstr(g, "display-name"), "홍길동") == 0);
        tangine_value_release(g);
    }
    tangine_value *g = NULL;
    tangine_error *e = validate(info1("name", S("  ")), &g);
    ASSERT_TRUE(e == NULL && g && strcmp(mstr(g, "display-name"), "person") == 0);
    tangine_error_free(e);
    tangine_value_release(g);
    g = NULL;
    e = validate(info1("name", S_own(repeat("가", 150))), &g);
    char *want = repeat("가", 100);
    ASSERT_TRUE(e == NULL && g && strcmp(mstr(g, "display-name"), want) == 0);
    free(want);
    tangine_error_free(e);
    tangine_value_release(g);
    unsetenv("TANGSTD_GOOGLE_TEST_CLIENT_ID");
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
