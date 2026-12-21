#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <tangstd/auth.h>

#include "../../src/auth/auth_internal.h"
#include "../../src/internal/internal.h"
#include "test.h"

#include <crypt.h>
#include <openssl/evp.h>
#include <openssl/hmac.h>

#include <stdlib.h>
#include <string.h>

#define SEC  1000000000LL
#define MIN  (60 * SEC)
#define HOUR (60 * MIN)

static const char test_secret[] = "test-secret-test-secret-test-secret-xx";

/* --- 도우미 --- */

static tangine_context *new_ctx(void) {
    tangine_context *ctx = tangine_map_context_create();
    tangine_map_context_set_value_destructor(ctx, tangine_value_release);
    return ctx;
}
static tangine_value *ctx_get(tangine_context *ctx, const char *k) { return ctx->get(ctx, k); }
static const char *ctx_str(tangine_context *ctx, const char *k) { return tangine_value_as_string(ctx_get(ctx, k), NULL); }

static tangine_spec *in_val(const char *name, tangine_value *v) { return tangine_in_spec_value(name, v); }
static tangine_spec *in_str(const char *name, const char *v) { return tangine_in_spec_value(name, tangine_value_string(v)); }
static tangine_spec *in_path(const char *name, const char *p) { return tangine_in_spec_path(name, &p, 1); }
static tangine_spec *out(const char *name, const char *p) { return p ? tangine_out_spec(name, &p, 1) : tangine_out_spec(name, NULL, 0); }
static void free_specs(tangine_spec **s, size_t n) { for (size_t i = 0; i < n; i++) tangine_spec_free(s[i]); }

static bool err_is(tangine_error *e, const char *msg) { return e && strcmp(tangine_error_message(e), msg) == 0; }
static bool err_prefix(tangine_error *e, const char *p) { return e && strncmp(tangine_error_message(e), p, strlen(p)) == 0; }
/* 오류가 있는지 보고 놓는다 */
static bool failed(tangine_error *e) { bool b = e != NULL; tangine_error_free(e); return b; }

static tangstd__auth_config cur(void) { tangstd__auth_config c; tangstd__auth_current_config(&c); return c; }
static void configure(const char *env, int64_t access, int64_t refresh, const char *mode) {
    tangstd_auth_config c = {env, access, refresh, mode};
    tangstd_auth_configure(&c);
}

/* t.Setenv 꼴: 이전 값을 돌려 놓을 수 있게 저장 */
static char *saved_env;
static bool had_env;
static void save_env(const char *name) {
    const char *v = getenv(name);
    had_env = v != NULL;
    saved_env = v ? strdup(v) : NULL;
}
static void restore_env(const char *name) {
    if (had_env) setenv(name, saved_env, 1);
    else unsetenv(name);
    free(saved_env);
    saved_env = NULL;
}

/* useJWTConfig — 시험용 JWT 비밀·TTL 설정(cleanup으로 되돌린다) */
static void use_jwt_config(void) {
    save_env("JWT_SECRET");
    setenv("JWT_SECRET", test_secret, 1);
    configure("JWT_SECRET", MIN, HOUR, NULL);
}
static void cleanup_jwt_config(void) {
    tangstd_auth_configure(NULL);
    restore_env("JWT_SECRET");
}

/* jwt.NewWithClaims(method, claims).SignedString(secret) 대응: header·payload JSON을 그대로 서명 */
static char *hs_sign(const EVP_MD *md, const char *alg, const char *payload, const char *secret) {
    tangstd__buf b = {0};
    char *h = tangstd__sprintf("{\"alg\":\"%s\",\"typ\":\"JWT\"}", alg);
    char *s1 = tangstd__base64_encode(h, strlen(h), TANGSTD__B64_RAW_URL);
    char *s2 = tangstd__base64_encode(payload, strlen(payload), TANGSTD__B64_RAW_URL);
    tangstd__buf_printf(&b, "%s.%s", s1, s2);
    unsigned char mac[EVP_MAX_MD_SIZE];
    unsigned int ml = 0;
    HMAC(md, secret, (int)strlen(secret), (const unsigned char *)b.data, b.len, mac, &ml);
    char *s3 = tangstd__base64_encode(mac, ml, TANGSTD__B64_RAW_URL);
    tangstd__buf_printf(&b, ".%s", s3);
    free(h); free(s1); free(s2); free(s3);
    return tangstd__buf_take(&b);
}

/* sampleClaim 대응 맵 */
static tangine_value *sample_claim(int64_t user_id, const char *email, const char *role, int64_t org_id) {
    tangine_value *m = tangine_value_map();
    tangine_value_map_set(m, "user_id", tangine_value_int(user_id));
    tangine_value_map_set(m, "email", tangine_value_string(email));
    tangine_value_map_set(m, "role", tangine_value_string(role));
    tangine_value_map_set(m, "org_id", tangine_value_int(org_id));
    return m;
}

static tangine_value *mget(const tangine_value *m, const char *k) {
    tangine_value *v = NULL;
    return tangine_value_map_get(m, k, &v) ? v : NULL;
}
static bool mint(const tangine_value *m, const char *k, int64_t want) {
    tangine_value *v = mget(m, k);
    return tangine_value_kind_of(v) == TANGINE_VALUE_INT && tangine_value_as_int(v) == want;
}
static bool mstr(const tangine_value *m, const char *k, const char *want) {
    const char *s = tangine_value_as_string(mget(m, k), NULL);
    return s && strcmp(s, want) == 0;
}

/* sign + parse 왕복 */
static tangine_value *parse(const char *tok) {
    tangine_value *c = NULL;
    tangine_error_free(tangstd__auth_parse_token(tok, &c));
    return c;
}
static char *sign(int64_t ttl, const char *ttl_name, const tangine_value *claims, int64_t *exp) {
    tangstd__auth_config c = cur();
    char *tok = NULL;
    int64_t x = 0;
    tangine_error_free(tangstd__auth_sign_token(&c, ttl, ttl_name, claims, &tok, &x));
    tangstd__auth_config_free(&c);
    if (exp) *exp = x;
    return tok;
}

/* --- 시험 --- */

/* TestFuncs */
static void test_funcs(void) {
    tangine_error *e = tangine_registry_check(&tangstd_auth_funcs, "src/auth");
    if (e) fprintf(stderr, "%s\n", tangine_error_message(e));
    ASSERT_NULL(e);
    tangine_error_free(e);
}

/* TestClaimsToMap */
static void test_claims_to_map(void) {
    tangine_value *m = NULL;
    tangine_error *e = tangstd__auth_claims_to_map(NULL, &m);
    ASSERT_TRUE(!e && tangine_value_kind_of(m) == TANGINE_VALUE_MAP && tangine_value_len(m) == 0);
    tangine_value_release(m);

    tangine_value *s = sample_claim(7, "e", "", 0);
    e = tangstd__auth_claims_to_map(s, &m);
    ASSERT_TRUE(!e && mint(m, "user_id", 7) && mstr(m, "email", "e"));
    tangine_value_release(m);
    tangine_value_release(s);

    /* make(chan int) 대응: JSON으로 마샬할 수 없는 값 */
    tangine_value *ch = tangine_value_ptr("chan int", NULL, NULL);
    ASSERT_TRUE(failed(tangstd__auth_claims_to_map(ch, &m)));
    tangine_value_release(ch);

    tangine_value *str = tangine_value_string("just a string");
    e = tangstd__auth_claims_to_map(str, &m);
    ASSERT_TRUE(err_is(e, "json: cannot unmarshal string into Go value of type jwt.MapClaims"));
    tangine_error_free(e);
    tangine_value_release(str);
}

/* TestConfigure */
static void test_configure(void) {
    configure("A", MIN, 0, "cookie");
    tangstd__auth_config c = cur();
    ASSERT_TRUE(strcmp(c.secret_env, "A") == 0 && c.access_ttl == MIN && strcmp(c.mode, "cookie") == 0);
    tangstd__auth_config_free(&c);
    configure("B", 0, 0, NULL);
    c = cur();
    ASSERT_TRUE(strcmp(c.secret_env, "B") == 0 && c.mode[0] == '\0');
    tangstd__auth_config_free(&c);
    tangstd_auth_configure(NULL);
}

/* TestCurrentConfig */
static void test_current_config(void) {
    tangstd_auth_configure(NULL);
    tangstd__auth_config c = cur();
    ASSERT_TRUE(c.secret_env[0] == '\0' && c.mode[0] == '\0' && c.access_ttl == 0 && c.refresh_ttl == 0);
    tangstd__auth_config_free(&c);
    configure(NULL, 0, 0, "hybrid");
    tangstd__auth_config snap = cur();
    configure(NULL, 0, 0, "bearer");
    ASSERT_STR_EQ(snap.mode, "hybrid");
    tangstd__auth_config_free(&snap);
    tangstd_auth_configure(NULL);
}

/* TestDecodeJSONNumber — decodeJSONNumber는 tangstd__json_decode(plain_numbers=true)가 맡는다 */
static void test_decode_json_number(void) {
    tangine_value *m = NULL;
    const char *j = "{\"id\":9007199254740993}";
    tangine_error *e = tangstd__json_decode(j, strlen(j), true, &m);
    ASSERT_TRUE(!e && mint(m, "id", 9007199254740993LL));
    tangine_value_release(m);
    ASSERT_TRUE(failed(tangstd__json_decode("nope", 4, true, &m)));
}

/* TestPlainNumbers — plainNumbers도 tangstd__json_decode(plain_numbers=true)가 맡는다 */
static void test_plain_numbers(void) {
    const char *j = "{\"id\":9007199254740993,\"f\":1.5,\"big\":1e30,\"list\":[2,\"s\"],\"s\":\"x\"}";
    tangine_value *m = NULL;
    ASSERT_NULL(tangstd__json_decode(j, strlen(j), true, &m));
    ASSERT_TRUE(mint(m, "id", 9007199254740993LL));
    tangine_value *f = mget(m, "f"), *big = mget(m, "big"), *list = mget(m, "list");
    ASSERT_TRUE(tangine_value_kind_of(f) == TANGINE_VALUE_FLOAT && tangine_value_as_float(f) == 1.5);
    ASSERT_TRUE(tangine_value_kind_of(big) == TANGINE_VALUE_FLOAT && tangine_value_as_float(big) == 1e30);
    ASSERT_TRUE(tangine_value_len(list) == 2 && tangine_value_kind_of(tangine_value_list_at(list, 0)) == TANGINE_VALUE_INT &&
                tangine_value_as_int(tangine_value_list_at(list, 0)) == 2);
    ASSERT_TRUE(mstr(m, "s", "x"));
    tangine_value_release(m);
}

/* TestDummyHash — 비용이 DefaultCost(10)인 유효한 bcrypt 해시 */
static void test_dummy_hash(void) {
    ASSERT_TRUE(strncmp(TANGSTD_AUTH_DUMMY_HASH, "$2a$10$", 7) == 0 && strlen(TANGSTD_AUTH_DUMMY_HASH) == 60);
    struct crypt_data *d = calloc(1, sizeof *d);
    char *r = crypt_rn("dummy", TANGSTD_AUTH_DUMMY_HASH, d, (int)sizeof *d);
    ASSERT_TRUE(r && strncmp(r, "$2a$10$", 7) == 0 && strlen(r) == 60);
    free(d);
}

/* TestGenerateResetToken */
static void test_generate_reset_token(void) {
    tangine_context *ctx = new_ctx();
    tangine_spec *s[2] = {out("token", "tok"), out("hash", "h")};
    ASSERT_NULL(tangstd_auth_generate_reset_token(ctx, s, 2, NULL));
    const char *tok = ctx_str(ctx, "tok");
    ASSERT_TRUE(tok && strlen(tok) == 64 && ctx_get(ctx, "h"));
    free_specs(s, 2);
    tangine_map_context_destroy(ctx);
}

/* TestHashPassword */
static void test_hash_password(void) {
    tangine_context *ctx = new_ctx();
    tangine_spec *o = out("hashed-password", "h");
    tangine_spec *s[2] = {in_str("password", "s3cret"), o};
    ASSERT_NULL(tangstd_auth_hash_password(ctx, s, 2, NULL));
    const char *hash = ctx_str(ctx, "h");
    ASSERT_TRUE(hash && strncmp(hash, "$2a$10$", 7) == 0);
    /* bcrypt.CompareHashAndPassword(hash, "s3cret") == nil */
    tangine_spec *v[2] = {in_str("password-hash", hash ? hash : ""), in_str("password", "s3cret")};
    double verdict = 0;
    void *ev = NULL;
    tangstd_auth_verify_password(ctx, v, 2, NULL, &verdict, &ev);
    ASSERT_TRUE(verdict == 1 && ev == NULL);
    tangine_value_release(ev);
    free_specs(v, 2);

    tangine_spec *only_out[1] = {o};
    ASSERT_TRUE(failed(tangstd_auth_hash_password(ctx, only_out, 1, NULL)));
    char long_pw[74];
    memset(long_pw, 'x', 73);
    long_pw[73] = '\0';
    tangine_spec *l[2] = {in_str("password", long_pw), o};
    tangine_error *e = tangstd_auth_hash_password(ctx, l, 2, NULL);
    ASSERT_TRUE(err_is(e, "bcrypt: password length exceeds 72 bytes"));
    tangine_error_free(e);
    tangine_spec *bad[2] = {in_str("password", "p"), out("hashed-password", NULL)};
    ASSERT_TRUE(failed(tangstd_auth_hash_password(ctx, bad, 2, NULL)));
    free_specs(s, 2);
    tangine_spec_free(l[0]);
    free_specs(bad, 2);
    tangine_map_context_destroy(ctx);
}

/* TestHashRefreshToken */
static void test_hash_refresh_token(void) {
    tangine_context *ctx = new_ctx();
    tangine_spec *o = out("hash", "h");
    tangine_spec *s[2] = {in_str("token", ""), o};
    ASSERT_NULL(tangstd_auth_hash_refresh_token(ctx, s, 2, NULL));
    ASSERT_STR_EQ(ctx_str(ctx, "h"), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    tangine_spec *a[2] = {in_str("token", "a"), o};
    ASSERT_NULL(tangstd_auth_hash_refresh_token(ctx, a, 2, NULL));
    char *ha = tangstd__auth_refresh_token_hash("a"), *hb = tangstd__auth_refresh_token_hash("b");
    ASSERT_TRUE(tangstd_test_str_eq(ctx_str(ctx, "h"), ha) && !tangstd_test_str_eq(ctx_str(ctx, "h"), hb));
    free(ha); free(hb);
    tangine_spec *only_out[1] = {o};
    ASSERT_TRUE(failed(tangstd_auth_hash_refresh_token(ctx, only_out, 1, NULL)));
    tangine_spec *bad[2] = {a[0], out("hash", NULL)};
    ASSERT_TRUE(failed(tangstd_auth_hash_refresh_token(ctx, bad, 2, NULL)));
    free_specs(s, 2);
    tangine_spec_free(a[0]);
    tangine_spec_free(bad[1]);
    tangine_map_context_destroy(ctx);
}

/* TestIssueTokenLargeID */
static void test_issue_token_large_id(void) {
    use_jwt_config();
    const int64_t id = 9007199254740993LL; /* 2^53 + 1 */
    tangine_context *ctx = new_ctx();
    tangine_value *user = tangine_value_map(), *nested = tangine_value_map(), *ids = tangine_value_list();
    tangine_value_list_append(ids, tangine_value_int(id));
    tangine_value_map_set(nested, "ids", ids);
    tangine_value_map_set(user, "user_id", tangine_value_int(id));
    tangine_value_map_set(user, "nested", nested);
    ctx->set(ctx, "user", user);
    tangine_spec *s[2] = {in_path("claims", "user"), out("access-token", "tok")};
    ASSERT_NULL(tangstd_auth_issue_token(ctx, s, 2, NULL));
    tangine_spec *v[2] = {in_val("token", tangine_value_retain(ctx_get(ctx, "tok"))), out("claims", "claims")};
    ASSERT_NULL(tangstd_auth_verify_token(ctx, v, 2, NULL));
    tangine_value *c = ctx_get(ctx, "claims");
    tangine_value *got_ids = mget(mget(c, "nested"), "ids");
    ASSERT_TRUE(mint(c, "user_id", id) && tangine_value_as_int(tangine_value_list_at(got_ids, 0)) == id);
    free_specs(s, 2);
    free_specs(v, 2);
    tangine_map_context_destroy(ctx);
    cleanup_jwt_config();
}

/* TestIssueToken */
static void test_issue_token(void) {
    use_jwt_config();
    tangine_context *ctx = new_ctx();
    ctx->set(ctx, "user", sample_claim(1, "a@b.c", "admin", 42));
    tangine_spec *s[3] = {in_path("claims", "user"), out("access-token", "access"), out("expires-at", "exp")};
    tangine_error *e = tangstd_auth_issue_token(ctx, s, 3, NULL);
    ASSERT_NULL(e);
    tangine_error_free(e);
    tangine_value *exp = ctx_get(ctx, "exp");
    int64_t now = tangstd__now();
    ASSERT_TRUE(tangine_value_kind_of(exp) == TANGINE_VALUE_TIME && tangine_value_as_time(exp) > now &&
                tangine_value_as_time(exp) <= now + MIN);
    tangine_value *c = parse(ctx_str(ctx, "access"));
    ASSERT_TRUE(c && mint(c, "user_id", 1) && mstr(c, "email", "a@b.c") && mstr(c, "role", "admin") && mint(c, "org_id", 42));
    tangine_value_release(c);

    ASSERT_NULL(tangstd_auth_issue_token(ctx, NULL, 0, NULL));
    tangine_spec *b1[1] = {out("access-token", NULL)}, *b2[1] = {out("expires-at", NULL)};
    ASSERT_TRUE(failed(tangstd_auth_issue_token(ctx, b1, 1, NULL)));
    ASSERT_TRUE(failed(tangstd_auth_issue_token(ctx, b2, 1, NULL)));
    configure("JWT_SECRET", 0, 0, NULL);
    e = tangstd_auth_issue_token(ctx, NULL, 0, NULL);
    ASSERT_TRUE(err_is(e, "auth: AccessTTL not configured"));
    tangine_error_free(e);
    free_specs(s, 3);
    free_specs(b1, 1);
    free_specs(b2, 1);
    tangine_map_context_destroy(ctx);
    cleanup_jwt_config();
}

/* TestJWTSecret */
static void test_jwt_secret(void) {
    tangstd__auth_config none = {(char *)"", 0, 0, (char *)""};
    char *got = NULL;
    ASSERT_TRUE(failed(tangstd__auth_jwt_secret(&none, &got)));
    save_env("AUTH_TEST_SECRET");
    tangstd__auth_config c = {(char *)"AUTH_TEST_SECRET", 0, 0, (char *)""};
    setenv("AUTH_TEST_SECRET", "", 1);
    tangine_error *e = tangstd__auth_jwt_secret(&c, &got);
    ASSERT_TRUE(err_is(e, "auth: AUTH_TEST_SECRET not set"));
    tangine_error_free(e);
    char s[TANGSTD__AUTH_MIN_SECRET_LEN + 1];
    memset(s, 's', TANGSTD__AUTH_MIN_SECRET_LEN - 1);
    s[TANGSTD__AUTH_MIN_SECRET_LEN - 1] = '\0';
    setenv("AUTH_TEST_SECRET", s, 1);
    e = tangstd__auth_jwt_secret(&c, &got);
    ASSERT_TRUE(err_is(e, "auth: AUTH_TEST_SECRET must be at least 32 bytes"));
    tangine_error_free(e);
    memset(s, '1', TANGSTD__AUTH_MIN_SECRET_LEN);
    s[TANGSTD__AUTH_MIN_SECRET_LEN] = '\0';
    setenv("AUTH_TEST_SECRET", s, 1);
    e = tangstd__auth_jwt_secret(&c, &got);
    ASSERT_TRUE(!e && tangstd_test_str_eq(got, s));
    free(got);
    memset(s, '2', TANGSTD__AUTH_MIN_SECRET_LEN);
    setenv("AUTH_TEST_SECRET", s, 1);
    tangine_error_free(tangstd__auth_jwt_secret(&c, &got));
    ASSERT_STR_EQ(got, s);
    free(got);
    restore_env("AUTH_TEST_SECRET");
}

/* TestNewOpaqueToken */
static void test_new_opaque_token(void) {
    tangine_context *ctx = new_ctx();
    tangine_spec *s[2] = {out("token", "tok"), out("hash", "h")};
    ASSERT_NULL(tangstd_auth_new_opaque_token(ctx, s, 2, NULL));
    char *tok = ctx_str(ctx, "tok") ? strdup(ctx_str(ctx, "tok")) : NULL;
    bool hex_ok = tok && strlen(tok) == 64 && strspn(tok, "0123456789abcdef") == 64;
    char *want = tok ? tangstd__auth_sha256_hex(tok, strlen(tok)) : NULL;
    ASSERT_TRUE(hex_ok && tangstd_test_str_eq(ctx_str(ctx, "h"), want));
    free(want);
    tangine_error_free(tangstd_auth_new_opaque_token(ctx, s, 2, NULL));
    ASSERT_FALSE(tangstd_test_str_eq(ctx_str(ctx, "tok"), tok));
    free(tok);
    tangine_spec *b1[1] = {out("token", NULL)}, *b2[1] = {out("hash", NULL)};
    ASSERT_TRUE(failed(tangstd_auth_new_opaque_token(ctx, b1, 1, NULL)));
    ASSERT_TRUE(failed(tangstd_auth_new_opaque_token(ctx, b2, 1, NULL)));
    free_specs(s, 2);
    free_specs(b1, 1);
    free_specs(b2, 1);
    tangine_map_context_destroy(ctx);
}

/* TestParseTokenRequiresExp */
static void test_parse_token_requires_exp(void) {
    use_jwt_config();
    char *no_exp = hs_sign(EVP_sha256(), "HS256", "{\"user_id\":1}", test_secret);
    tangine_value *c = NULL;
    tangine_error *e = tangstd__auth_parse_token(no_exp, &c);
    ASSERT_TRUE(err_is(e, "token has invalid claims: token is missing required claim: exp claim is required"));
    tangine_error_free(e);
    free(no_exp);
    cleanup_jwt_config();
}

/* TestParseToken */
static void test_parse_token(void) {
    use_jwt_config();
    tangine_value *sc = tangine_value_map();
    tangine_value_map_set(sc, "role", tangine_value_string("admin"));
    char *tok = sign(MIN, "AccessTTL", sc, NULL);
    tangine_value_release(sc);
    tangine_value *c = parse(tok);
    ASSERT_TRUE(c && mstr(c, "role", "admin"));
    tangine_value_release(c);

    char *exp_payload = tangstd__sprintf("{\"exp\":%lld}", (long long)(tangstd__now() / SEC - 60));
    char *bad[] = {
        strdup("garbage.not.jwt"),
        /* alg=none, payload {"user_id":1}, 빈 서명 */
        strdup("eyJhbGciOiJub25lIiwidHlwIjoiSldUIn0.eyJ1c2VyX2lkIjoxfQ."),
        hs_sign(EVP_sha256(), "HS256", "{\"a\":1}", "other-secret"),
        hs_sign(EVP_sha256(), "HS256", exp_payload, test_secret),
        hs_sign(EVP_sha512(), "HS512", "{\"a\":1}", test_secret),
    };
    const char *want[] = {
        "token is malformed: could not JSON decode header: invalid character '\\x81' looking for beginning of value",
        "token signature is invalid: signing method none is invalid",
        "token signature is invalid: signature is invalid",
        "token has invalid claims: token is expired by 1m0s",
        "token signature is invalid: signing method HS512 is invalid",
    };
    free(exp_payload);
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        tangine_value *x = NULL;
        tangine_error *e = tangstd__auth_parse_token(bad[i], &x);
        ASSERT_TRUE(e != NULL && x == NULL);
        /* 메시지가 golang-jwt와 같은지(만료 초는 경계에서 1초 어긋날 수 있어 접두만) */
        if (i == 0) ASSERT_TRUE(err_prefix(e, want[0]));
        else if (i == 3) ASSERT_TRUE(err_prefix(e, "token has invalid claims: token is expired by 1m"));
        else if (!err_is(e, want[i])) { fprintf(stderr, "got %s\n", tangine_error_message(e)); ASSERT_TRUE(false); }
        tangine_error_free(e);
        free(bad[i]);
    }

    tangstd_auth_configure(NULL);
    ASSERT_TRUE(failed(tangstd__auth_parse_token(tok, &c)));
    free(tok);
    cleanup_jwt_config();
}

/* TestRefreshRotate */
static void test_refresh_rotate(void) {
    use_jwt_config();
    tangine_context *ctx = new_ctx();
    tangine_value *claims = tangine_value_map();
    tangine_value_map_set(claims, "user_id", tangine_value_int(9007199254740993LL));
    tangine_value_map_set(claims, "role", tangine_value_string("admin"));
    tangine_value_map_set(claims, "org_id", tangine_value_int(42));
    static const char *names[6] = {"claims", "old-hash", "access-token", "refresh-token", "refresh-hash", "expires-at"};
    static const char *paths[6] = {"claims", "old", "access", "refresh", "refresh-hash", "exp"};
    tangine_spec *outs[6];
    for (int i = 0; i < 6; i++) outs[i] = out(names[i], paths[i]);
    char *tok = sign(2 * HOUR, "RefreshTTL", claims, NULL);

    ASSERT_TRUE(failed(tangstd_auth_refresh_rotate(ctx, NULL, 0, NULL)));
    tangine_spec *g[1] = {in_str("refresh-token", "garbage.not.jwt")};
    tangine_error *e = tangstd_auth_refresh_rotate(ctx, g, 1, NULL);
    ASSERT_TRUE(err_prefix(e, "auth: verify refresh token:"));
    tangine_error_free(e);
    char *access0 = sign(MIN, "AccessTTL", claims, NULL);
    tangine_spec *a0[1] = {in_str("refresh-token", access0)};
    e = tangstd_auth_refresh_rotate(ctx, a0, 1, NULL);
    ASSERT_TRUE(err_is(e, "auth: access token used as refresh token"));
    tangine_error_free(e);

    /* 정상 경로 */
    tangine_spec *s[7] = {in_str("refresh-token", tok)};
    for (int i = 0; i < 6; i++) s[i + 1] = outs[i];
    e = tangstd_auth_refresh_rotate(ctx, s, 7, NULL);
    ASSERT_NULL(e);
    tangine_error_free(e);
    tangine_value *c = ctx_get(ctx, "claims");
    ASSERT_TRUE(tangine_value_len(c) == 3 && mint(c, "user_id", 9007199254740993LL) && mint(c, "org_id", 42) &&
                mstr(c, "role", "admin"));
    char *old_h = tangstd__auth_refresh_token_hash(tok);
    ASSERT_STR_EQ(ctx_str(ctx, "old"), old_h);
    free(old_h);
    const char *new_refresh = ctx_str(ctx, "refresh");
    char *nh = tangstd__auth_refresh_token_hash(new_refresh);
    ASSERT_TRUE(new_refresh && strcmp(new_refresh, tok) != 0 && tangstd_test_str_eq(ctx_str(ctx, "refresh-hash"), nh));
    free(nh);
    tangine_value *exp = ctx_get(ctx, "exp");
    ASSERT_TRUE(tangine_value_kind_of(exp) == TANGINE_VALUE_TIME && tangine_value_as_time(exp) >= tangstd__now() + 59 * MIN);
    tangine_value *ac = parse(ctx_str(ctx, "access"));
    ASSERT_TRUE(ac && mint(ac, "user_id", 9007199254740993LL) && mget(ac, "typ") == NULL);
    tangine_value_release(ac);
    tangine_value *rc = parse(new_refresh);
    ASSERT_TRUE(rc && mint(rc, "org_id", 42) && mstr(rc, "typ", "refresh"));
    tangine_value_release(rc);

    /* 출력마다 실패 */
    for (int i = 0; i < 6; i++) {
        tangine_spec *b[7];
        memcpy(b, s, sizeof b);
        b[i + 1] = out(names[i], NULL);
        if (!failed(tangstd_auth_refresh_rotate(ctx, b, 7, NULL))) {
            fprintf(stderr, "expected output error for %s\n", names[i]);
            ASSERT_TRUE(false);
        }
        tangine_spec_free(b[i + 1]);
    }

    /* 서명 실패: 발급 뒤 TTL이 빠짐 */
    configure("JWT_SECRET", 0, HOUR, NULL);
    e = tangstd_auth_refresh_rotate(ctx, s, 1, NULL);
    ASSERT_TRUE(err_prefix(e, "auth: issue access token:"));
    tangine_error_free(e);
    configure("JWT_SECRET", MIN, 0, NULL);
    e = tangstd_auth_refresh_rotate(ctx, s, 1, NULL);
    ASSERT_TRUE(err_prefix(e, "auth: issue refresh token:"));
    tangine_error_free(e);

    tangine_spec_free(s[0]);
    tangine_spec_free(g[0]);
    tangine_spec_free(a0[0]);
    free_specs(outs, 6);
    free(tok);
    free(access0);
    tangine_value_release(claims);
    tangine_map_context_destroy(ctx);
    cleanup_jwt_config();
}

/* TestRefreshTokenHash */
static void test_refresh_token_hash(void) {
    char *h = tangstd__auth_refresh_token_hash("");
    ASSERT_STR_EQ(h, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    free(h);
    char *a = tangstd__auth_refresh_token_hash("a"), *b = tangstd__auth_refresh_token_hash("b");
    ASSERT_FALSE(tangstd_test_str_eq(a, b));
    free(a); free(b);
}

/* TestRefreshToken */
static void test_refresh_token(void) {
    use_jwt_config();
    tangine_context *ctx = new_ctx();
    tangine_value *cl = tangine_value_map();
    tangine_value_map_set(cl, "user_id", tangine_value_int(7));
    tangine_spec *s[4] = {in_val("claims", cl), out("refresh-token", "r"), out("expires-at", "r-exp"), out("hash", "r-hash")};
    ASSERT_NULL(tangstd_auth_refresh_token(ctx, s, 4, NULL));
    const char *tok = ctx_str(ctx, "r");
    char *h = tangstd__auth_refresh_token_hash(tok);
    ASSERT_STR_EQ(ctx_str(ctx, "r-hash"), h);
    free(h);
    tangine_value *exp = ctx_get(ctx, "r-exp");
    ASSERT_TRUE(tangine_value_kind_of(exp) == TANGINE_VALUE_TIME && tangine_value_as_time(exp) >= tangstd__now() + 59 * MIN);
    tangine_value *c = parse(tok);
    ASSERT_TRUE(c && mint(c, "user_id", 7));
    tangine_value_release(c);

    tangine_spec *b1[1] = {out("refresh-token", NULL)}, *b2[1] = {out("expires-at", NULL)}, *b3[1] = {out("hash", NULL)};
    ASSERT_TRUE(failed(tangstd_auth_refresh_token(ctx, b1, 1, NULL)));
    ASSERT_TRUE(failed(tangstd_auth_refresh_token(ctx, b2, 1, NULL)));
    ASSERT_TRUE(failed(tangstd_auth_refresh_token(ctx, b3, 1, NULL)));
    configure("JWT_SECRET", MIN, 0, NULL);
    tangine_error *e = tangstd_auth_refresh_token(ctx, NULL, 0, NULL);
    ASSERT_TRUE(err_is(e, "auth: RefreshTTL not configured"));
    tangine_error_free(e);
    free_specs(s, 4);
    free_specs(b1, 1);
    free_specs(b2, 1);
    free_specs(b3, 1);
    tangine_map_context_destroy(ctx);
    cleanup_jwt_config();
}

/* TestSignToken */
static void test_sign_token(void) {
    use_jwt_config();
    int64_t before = tangstd__now();
    tangine_value *sc = sample_claim(5, "", "", 0);
    int64_t exp = 0;
    char *tok = sign(MIN, "AccessTTL", sc, &exp);
    ASSERT_TRUE(tok && tok[0]);
    ASSERT_TRUE(exp >= before + MIN && exp <= tangstd__now() + MIN);
    tangine_value *c = tok ? parse(tok) : NULL;
    ASSERT_TRUE(c && mint(c, "user_id", 5) && mint(c, "exp", exp / SEC));
    const char *jti = tangine_value_as_string(mget(c, "jti"), NULL);
    ASSERT_TRUE(jti && strlen(jti) == 32);
    tangine_value_release(c);
    char *tok2 = sign(MIN, "AccessTTL", sc, NULL);
    ASSERT_FALSE(tangstd_test_str_eq(tok, tok2));
    free(tok); free(tok2);

    tangstd__auth_config empty = {(char *)"", 0, 0, (char *)""};
    char *t = NULL;
    ASSERT_TRUE(failed(tangstd__auth_sign_token(&empty, MIN, "AccessTTL", NULL, &t, &exp)));
    tangstd__auth_config cfg = cur();
    tangine_error *e = tangstd__auth_sign_token(&cfg, 0, "RefreshTTL", NULL, &t, &exp);
    ASSERT_TRUE(err_is(e, "auth: RefreshTTL not configured"));
    tangine_error_free(e);
    tangine_value *scalar = tangine_value_string("scalar");
    e = tangstd__auth_sign_token(&cfg, MIN, "AccessTTL", scalar, &t, &exp);
    ASSERT_TRUE(err_prefix(e, "auth: marshal claims:"));
    tangine_error_free(e);
    tangine_value_release(scalar);
    tangstd__auth_config_free(&cfg);
    tangine_value_release(sc);
    cleanup_jwt_config();
}

/* TestSignTokenTyp */
static void test_sign_token_typ(void) {
    use_jwt_config();
    char *access = sign(MIN, "AccessTTL", NULL, NULL);
    char *refresh = sign(HOUR, "RefreshTTL", NULL, NULL);
    tangine_value *ac = parse(access), *rc = parse(refresh);
    ASSERT_TRUE(ac && mget(ac, "typ") == NULL && !tangine_value_map_get(ac, "typ", &(tangine_value *){NULL}));
    ASSERT_TRUE(rc && mstr(rc, "typ", "refresh"));
    tangine_value_release(ac);
    tangine_value_release(rc);
    free(access);
    free(refresh);
    cleanup_jwt_config();
}

/* TestVerifyPassword */
static void test_verify_password(void) {
    tangine_context *ctx = new_ctx();
    char setting[CRYPT_GENSALT_OUTPUT_SIZE];
    crypt_gensalt_rn("$2a$", 4, NULL, 0, setting, (int)sizeof setting); /* bcrypt.MinCost */
    struct crypt_data *d = calloc(1, sizeof *d);
    char *hash = strdup(crypt_rn("s3cret", setting, d, (int)sizeof *d));
    free(d);
    struct { tangine_value *h; tangine_value *p; double want; const char *msg; bool no_hash; } cases[] = {
        {tangine_value_string(hash), tangine_value_string("s3cret"), 1, NULL, false},
        {tangine_value_string(hash), tangine_value_string("wrong"), -1,
         "crypto/bcrypt: hashedPassword is not the hash of the given password", false},
        {tangine_value_string(TANGSTD_AUTH_DUMMY_HASH), tangine_value_string("anything"), -1, "", false},
        {tangine_value_string("short"), tangine_value_string("x"), -1,
         "crypto/bcrypt: hashedSecret too short to be a bcrypted password", false},
        {NULL, tangine_value_string("x"), -1, NULL, true},                       /* missing hash */
        {tangine_value_string(""), tangine_value_string("dummy"), -1, NULL, true}, /* empty hash */
        {tangine_value_int(42), tangine_value_string("x"), -1, "", false},         /* mistyped hash */
        {tangine_value_string(hash), NULL, -1, "", false},                         /* missing password */
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        tangine_spec *s[2];
        size_t n = 0;
        if (cases[i].h) s[n++] = in_val("password-hash", cases[i].h);
        if (cases[i].p) s[n++] = in_val("password", cases[i].p);
        double v = 0;
        void *ev = NULL;
        ASSERT_TRUE(tangstd_auth_verify_password(ctx, s, n, NULL, &v, &ev) == TANGINE_OK);
        tangine_error *err = ev ? tangine_value_as_error(ev) : NULL;
        bool ok = v == cases[i].want;
        if (cases[i].want == 1) ok = ok && ev == NULL;
        else if (cases[i].no_hash) ok = ok && tangine_error_as(err, TANGSTD_AUTH_ERR_NO_PASSWORD_HASH) != NULL &&
                                        strcmp(tangine_error_message(err), "auth: no password hash") == 0;
        else {
            ok = ok && err != NULL && tangine_error_as(err, TANGSTD_AUTH_ERR_NO_PASSWORD_HASH) == NULL;
            if (cases[i].msg && cases[i].msg[0]) ok = ok && strcmp(tangine_error_message(err), cases[i].msg) == 0;
        }
        if (!ok) { fprintf(stderr, "verify case %zu: %g %s\n", i, v, tangine_error_message(err)); ASSERT_TRUE(false); }
        else ASSERT_TRUE(true);
        tangine_value_release(ev);
        free_specs(s, n);
    }
    free(hash);
    tangine_map_context_destroy(ctx);
}

/* TestVerifyTokenRefusesRefresh */
static void test_verify_token_refuses_refresh(void) {
    use_jwt_config();
    tangine_value *sc = sample_claim(9, "", "", 0);
    char *access = sign(MIN, "AccessTTL", sc, NULL);
    char *refresh = sign(HOUR, "RefreshTTL", sc, NULL);
    tangine_value_release(sc);
    tangine_context *ctx = new_ctx();
    tangine_spec *o = out("claims", "me");
    tangine_spec *a[2] = {in_str("token", access), o}, *r[2] = {in_str("token", refresh), o};
    ASSERT_NULL(tangstd_auth_verify_token(ctx, a, 2, NULL));
    tangine_error *e = tangstd_auth_verify_token(ctx, r, 2, NULL);
    ASSERT_TRUE(err_is(e, "auth: refresh token used as access token"));
    tangine_error_free(e);
    tangine_spec_free(a[0]);
    free_specs(r, 2);
    free(access);
    free(refresh);
    tangine_map_context_destroy(ctx);
    cleanup_jwt_config();
}

/* TestVerifyToken */
static void test_verify_token(void) {
    use_jwt_config();
    tangine_value *sc = sample_claim(9, "", "user", 0);
    char *tok = sign(MIN, "AccessTTL", sc, NULL);
    tangine_value_release(sc);
    tangine_context *ctx = new_ctx();
    tangine_spec *in = in_str("token", tok);
    tangine_spec *s[2] = {in, out("claims", "me")};
    ASSERT_NULL(tangstd_auth_verify_token(ctx, s, 2, NULL));
    tangine_value *c = ctx_get(ctx, "me");
    ASSERT_TRUE(tangine_value_kind_of(c) == TANGINE_VALUE_MAP && mint(c, "user_id", 9) && mstr(c, "role", "user"));

    ASSERT_TRUE(failed(tangstd_auth_verify_token(ctx, NULL, 0, NULL)));
    tangine_spec *g[1] = {in_str("token", "garbage.not.jwt")};
    ASSERT_TRUE(failed(tangstd_auth_verify_token(ctx, g, 1, NULL)));
    tangine_spec *b[2] = {in, out("claims", NULL)};
    ASSERT_TRUE(failed(tangstd_auth_verify_token(ctx, b, 2, NULL)));
    free_specs(s, 2);
    tangine_spec_free(g[0]);
    tangine_spec_free(b[1]);
    free(tok);
    tangine_map_context_destroy(ctx);
    cleanup_jwt_config();
}

void run_tests(void) {
    test_funcs();
    test_claims_to_map();
    test_configure();
    test_current_config();
    test_decode_json_number();
    test_plain_numbers();
    test_dummy_hash();
    test_generate_reset_token();
    test_hash_password();
    test_hash_refresh_token();
    test_issue_token_large_id();
    test_issue_token();
    test_jwt_secret();
    test_new_opaque_token();
    test_parse_token_requires_exp();
    test_parse_token();
    test_refresh_rotate();
    test_refresh_token_hash();
    test_refresh_token();
    test_sign_token();
    test_sign_token_typ();
    test_verify_password();
    test_verify_token_refuses_refresh();
    test_verify_token();
}
