#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <tangostd/auth.h>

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

static toulmin_context *new_ctx(void) {
    toulmin_context *ctx = toulmin_map_context_create();
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    return ctx;
}
static toulmin_value *ctx_get(toulmin_context *ctx, const char *k) { return ctx->get(ctx, k); }
static const char *ctx_str(toulmin_context *ctx, const char *k) { return toulmin_value_as_string(ctx_get(ctx, k), NULL); }

static toulmin_spec *in_val(const char *name, toulmin_value *v) { return toulmin_in_spec_value(name, v); }
static toulmin_spec *in_str(const char *name, const char *v) { return toulmin_in_spec_value(name, toulmin_value_string(v)); }
static toulmin_spec *in_path(const char *name, const char *p) { return toulmin_in_spec_path(name, &p, 1); }
static toulmin_spec *out(const char *name, const char *p) { return p ? toulmin_out_spec(name, &p, 1) : toulmin_out_spec(name, NULL, 0); }
static void free_specs(toulmin_spec **s, size_t n) { for (size_t i = 0; i < n; i++) toulmin_spec_free(s[i]); }

static bool err_is(toulmin_error *e, const char *msg) { return e && strcmp(toulmin_error_message(e), msg) == 0; }
static bool err_prefix(toulmin_error *e, const char *p) { return e && strncmp(toulmin_error_message(e), p, strlen(p)) == 0; }
/* 오류가 있는지 보고 놓는다 */
static bool failed(toulmin_error *e) { bool b = e != NULL; toulmin_error_free(e); return b; }

static tangostd__auth_config cur(void) { tangostd__auth_config c; tangostd__auth_current_config(&c); return c; }
static void configure(const char *env, int64_t access, int64_t refresh, const char *mode) {
    tangostd_auth_config c = {env, access, refresh, mode};
    tangostd_auth_configure(&c);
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
    tangostd_auth_configure(NULL);
    restore_env("JWT_SECRET");
}

/* jwt.NewWithClaims(method, claims).SignedString(secret) 대응: header·payload JSON을 그대로 서명 */
static char *hs_sign(const EVP_MD *md, const char *alg, const char *payload, const char *secret) {
    tangostd__buf b = {0};
    char *h = tangostd__sprintf("{\"alg\":\"%s\",\"typ\":\"JWT\"}", alg);
    char *s1 = tangostd__base64_encode(h, strlen(h), TANGOSTD__B64_RAW_URL);
    char *s2 = tangostd__base64_encode(payload, strlen(payload), TANGOSTD__B64_RAW_URL);
    tangostd__buf_printf(&b, "%s.%s", s1, s2);
    unsigned char mac[EVP_MAX_MD_SIZE];
    unsigned int ml = 0;
    HMAC(md, secret, (int)strlen(secret), (const unsigned char *)b.data, b.len, mac, &ml);
    char *s3 = tangostd__base64_encode(mac, ml, TANGOSTD__B64_RAW_URL);
    tangostd__buf_printf(&b, ".%s", s3);
    free(h); free(s1); free(s2); free(s3);
    return tangostd__buf_take(&b);
}

/* sampleClaim 대응 맵 */
static toulmin_value *sample_claim(int64_t user_id, const char *email, const char *role, int64_t org_id) {
    toulmin_value *m = toulmin_value_map();
    toulmin_value_map_set(m, "user_id", toulmin_value_int(user_id));
    toulmin_value_map_set(m, "email", toulmin_value_string(email));
    toulmin_value_map_set(m, "role", toulmin_value_string(role));
    toulmin_value_map_set(m, "org_id", toulmin_value_int(org_id));
    return m;
}

static toulmin_value *mget(const toulmin_value *m, const char *k) {
    toulmin_value *v = NULL;
    return toulmin_value_map_get(m, k, &v) ? v : NULL;
}
static bool mint(const toulmin_value *m, const char *k, int64_t want) {
    toulmin_value *v = mget(m, k);
    return toulmin_value_kind_of(v) == TOULMIN_VALUE_INT && toulmin_value_as_int(v) == want;
}
static bool mstr(const toulmin_value *m, const char *k, const char *want) {
    const char *s = toulmin_value_as_string(mget(m, k), NULL);
    return s && strcmp(s, want) == 0;
}

/* sign + parse 왕복 */
static toulmin_value *parse(const char *tok) {
    toulmin_value *c = NULL;
    toulmin_error_free(tangostd__auth_parse_token(tok, &c));
    return c;
}
static char *sign(int64_t ttl, const char *ttl_name, const toulmin_value *claims, int64_t *exp) {
    tangostd__auth_config c = cur();
    char *tok = NULL;
    int64_t x = 0;
    toulmin_error_free(tangostd__auth_sign_token(&c, ttl, ttl_name, claims, &tok, &x));
    tangostd__auth_config_free(&c);
    if (exp) *exp = x;
    return tok;
}

/* --- 시험 --- */

/* TestFuncs */
static void test_funcs(void) {
    toulmin_error *e = toulmin_registry_check(&tangostd_auth_funcs, "src/auth");
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    toulmin_error_free(e);
}

/* TestClaimsToMap */
static void test_claims_to_map(void) {
    toulmin_value *m = NULL;
    toulmin_error *e = tangostd__auth_claims_to_map(NULL, &m);
    ASSERT_TRUE(!e && toulmin_value_kind_of(m) == TOULMIN_VALUE_MAP && toulmin_value_len(m) == 0);
    toulmin_value_release(m);

    toulmin_value *s = sample_claim(7, "e", "", 0);
    e = tangostd__auth_claims_to_map(s, &m);
    ASSERT_TRUE(!e && mint(m, "user_id", 7) && mstr(m, "email", "e"));
    toulmin_value_release(m);
    toulmin_value_release(s);

    /* make(chan int) 대응: JSON으로 마샬할 수 없는 값 */
    toulmin_value *ch = toulmin_value_ptr("chan int", NULL, NULL);
    ASSERT_TRUE(failed(tangostd__auth_claims_to_map(ch, &m)));
    toulmin_value_release(ch);

    toulmin_value *str = toulmin_value_string("just a string");
    e = tangostd__auth_claims_to_map(str, &m);
    ASSERT_TRUE(err_is(e, "json: cannot unmarshal string into Go value of type jwt.MapClaims"));
    toulmin_error_free(e);
    toulmin_value_release(str);
}

/* TestConfigure */
static void test_configure(void) {
    configure("A", MIN, 0, "cookie");
    tangostd__auth_config c = cur();
    ASSERT_TRUE(strcmp(c.secret_env, "A") == 0 && c.access_ttl == MIN && strcmp(c.mode, "cookie") == 0);
    tangostd__auth_config_free(&c);
    configure("B", 0, 0, NULL);
    c = cur();
    ASSERT_TRUE(strcmp(c.secret_env, "B") == 0 && c.mode[0] == '\0');
    tangostd__auth_config_free(&c);
    tangostd_auth_configure(NULL);
}

/* TestCurrentConfig */
static void test_current_config(void) {
    tangostd_auth_configure(NULL);
    tangostd__auth_config c = cur();
    ASSERT_TRUE(c.secret_env[0] == '\0' && c.mode[0] == '\0' && c.access_ttl == 0 && c.refresh_ttl == 0);
    tangostd__auth_config_free(&c);
    configure(NULL, 0, 0, "hybrid");
    tangostd__auth_config snap = cur();
    configure(NULL, 0, 0, "bearer");
    ASSERT_STR_EQ(snap.mode, "hybrid");
    tangostd__auth_config_free(&snap);
    tangostd_auth_configure(NULL);
}

/* TestDecodeJSONNumber — decodeJSONNumber는 tangostd__json_decode(plain_numbers=true)가 맡는다 */
static void test_decode_json_number(void) {
    toulmin_value *m = NULL;
    const char *j = "{\"id\":9007199254740993}";
    toulmin_error *e = tangostd__json_decode(j, strlen(j), true, &m);
    ASSERT_TRUE(!e && mint(m, "id", 9007199254740993LL));
    toulmin_value_release(m);
    ASSERT_TRUE(failed(tangostd__json_decode("nope", 4, true, &m)));
}

/* TestPlainNumbers — plainNumbers도 tangostd__json_decode(plain_numbers=true)가 맡는다 */
static void test_plain_numbers(void) {
    const char *j = "{\"id\":9007199254740993,\"f\":1.5,\"big\":1e30,\"list\":[2,\"s\"],\"s\":\"x\"}";
    toulmin_value *m = NULL;
    ASSERT_NULL(tangostd__json_decode(j, strlen(j), true, &m));
    ASSERT_TRUE(mint(m, "id", 9007199254740993LL));
    toulmin_value *f = mget(m, "f"), *big = mget(m, "big"), *list = mget(m, "list");
    ASSERT_TRUE(toulmin_value_kind_of(f) == TOULMIN_VALUE_FLOAT && toulmin_value_as_float(f) == 1.5);
    ASSERT_TRUE(toulmin_value_kind_of(big) == TOULMIN_VALUE_FLOAT && toulmin_value_as_float(big) == 1e30);
    ASSERT_TRUE(toulmin_value_len(list) == 2 && toulmin_value_kind_of(toulmin_value_list_at(list, 0)) == TOULMIN_VALUE_INT &&
                toulmin_value_as_int(toulmin_value_list_at(list, 0)) == 2);
    ASSERT_TRUE(mstr(m, "s", "x"));
    toulmin_value_release(m);
}

/* TestDummyHash — 비용이 DefaultCost(10)인 유효한 bcrypt 해시 */
static void test_dummy_hash(void) {
    ASSERT_TRUE(strncmp(TANGOSTD_AUTH_DUMMY_HASH, "$2a$10$", 7) == 0 && strlen(TANGOSTD_AUTH_DUMMY_HASH) == 60);
    struct crypt_data *d = calloc(1, sizeof *d);
    char *r = crypt_rn("dummy", TANGOSTD_AUTH_DUMMY_HASH, d, (int)sizeof *d);
    ASSERT_TRUE(r && strncmp(r, "$2a$10$", 7) == 0 && strlen(r) == 60);
    free(d);
}

/* TestGenerateResetToken */
static void test_generate_reset_token(void) {
    toulmin_context *ctx = new_ctx();
    toulmin_spec *s[2] = {out("token", "tok"), out("hash", "h")};
    ASSERT_NULL(tangostd_auth_generate_reset_token(ctx, s, 2, NULL));
    const char *tok = ctx_str(ctx, "tok");
    ASSERT_TRUE(tok && strlen(tok) == 64 && ctx_get(ctx, "h"));
    free_specs(s, 2);
    toulmin_map_context_destroy(ctx);
}

/* TestHashPassword */
static void test_hash_password(void) {
    toulmin_context *ctx = new_ctx();
    toulmin_spec *o = out("hashed-password", "h");
    toulmin_spec *s[2] = {in_str("password", "s3cret"), o};
    ASSERT_NULL(tangostd_auth_hash_password(ctx, s, 2, NULL));
    const char *hash = ctx_str(ctx, "h");
    ASSERT_TRUE(hash && strncmp(hash, "$2a$10$", 7) == 0);
    /* bcrypt.CompareHashAndPassword(hash, "s3cret") == nil */
    toulmin_spec *v[2] = {in_str("password-hash", hash ? hash : ""), in_str("password", "s3cret")};
    double verdict = 0;
    void *ev = NULL;
    tangostd_auth_verify_password(ctx, v, 2, NULL, &verdict, &ev);
    ASSERT_TRUE(verdict == 1 && ev == NULL);
    toulmin_value_release(ev);
    free_specs(v, 2);

    toulmin_spec *only_out[1] = {o};
    ASSERT_TRUE(failed(tangostd_auth_hash_password(ctx, only_out, 1, NULL)));
    char long_pw[74];
    memset(long_pw, 'x', 73);
    long_pw[73] = '\0';
    toulmin_spec *l[2] = {in_str("password", long_pw), o};
    toulmin_error *e = tangostd_auth_hash_password(ctx, l, 2, NULL);
    ASSERT_TRUE(err_is(e, "bcrypt: password length exceeds 72 bytes"));
    toulmin_error_free(e);
    toulmin_spec *bad[2] = {in_str("password", "p"), out("hashed-password", NULL)};
    ASSERT_TRUE(failed(tangostd_auth_hash_password(ctx, bad, 2, NULL)));
    free_specs(s, 2);
    toulmin_spec_free(l[0]);
    free_specs(bad, 2);
    toulmin_map_context_destroy(ctx);
}

/* TestHashRefreshToken */
static void test_hash_refresh_token(void) {
    toulmin_context *ctx = new_ctx();
    toulmin_spec *o = out("hash", "h");
    toulmin_spec *s[2] = {in_str("token", ""), o};
    ASSERT_NULL(tangostd_auth_hash_refresh_token(ctx, s, 2, NULL));
    ASSERT_STR_EQ(ctx_str(ctx, "h"), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    toulmin_spec *a[2] = {in_str("token", "a"), o};
    ASSERT_NULL(tangostd_auth_hash_refresh_token(ctx, a, 2, NULL));
    char *ha = tangostd__auth_refresh_token_hash("a"), *hb = tangostd__auth_refresh_token_hash("b");
    ASSERT_TRUE(tangostd_test_str_eq(ctx_str(ctx, "h"), ha) && !tangostd_test_str_eq(ctx_str(ctx, "h"), hb));
    free(ha); free(hb);
    toulmin_spec *only_out[1] = {o};
    ASSERT_TRUE(failed(tangostd_auth_hash_refresh_token(ctx, only_out, 1, NULL)));
    toulmin_spec *bad[2] = {a[0], out("hash", NULL)};
    ASSERT_TRUE(failed(tangostd_auth_hash_refresh_token(ctx, bad, 2, NULL)));
    free_specs(s, 2);
    toulmin_spec_free(a[0]);
    toulmin_spec_free(bad[1]);
    toulmin_map_context_destroy(ctx);
}

/* TestIssueTokenLargeID */
static void test_issue_token_large_id(void) {
    use_jwt_config();
    const int64_t id = 9007199254740993LL; /* 2^53 + 1 */
    toulmin_context *ctx = new_ctx();
    toulmin_value *user = toulmin_value_map(), *nested = toulmin_value_map(), *ids = toulmin_value_list();
    toulmin_value_list_append(ids, toulmin_value_int(id));
    toulmin_value_map_set(nested, "ids", ids);
    toulmin_value_map_set(user, "user_id", toulmin_value_int(id));
    toulmin_value_map_set(user, "nested", nested);
    ctx->set(ctx, "user", user);
    toulmin_spec *s[2] = {in_path("claims", "user"), out("access-token", "tok")};
    ASSERT_NULL(tangostd_auth_issue_token(ctx, s, 2, NULL));
    toulmin_spec *v[2] = {in_val("token", toulmin_value_retain(ctx_get(ctx, "tok"))), out("claims", "claims")};
    ASSERT_NULL(tangostd_auth_verify_token(ctx, v, 2, NULL));
    toulmin_value *c = ctx_get(ctx, "claims");
    toulmin_value *got_ids = mget(mget(c, "nested"), "ids");
    ASSERT_TRUE(mint(c, "user_id", id) && toulmin_value_as_int(toulmin_value_list_at(got_ids, 0)) == id);
    free_specs(s, 2);
    free_specs(v, 2);
    toulmin_map_context_destroy(ctx);
    cleanup_jwt_config();
}

/* TestIssueToken */
static void test_issue_token(void) {
    use_jwt_config();
    toulmin_context *ctx = new_ctx();
    ctx->set(ctx, "user", sample_claim(1, "a@b.c", "admin", 42));
    toulmin_spec *s[3] = {in_path("claims", "user"), out("access-token", "access"), out("expires-at", "exp")};
    toulmin_error *e = tangostd_auth_issue_token(ctx, s, 3, NULL);
    ASSERT_NULL(e);
    toulmin_error_free(e);
    toulmin_value *exp = ctx_get(ctx, "exp");
    int64_t now = tangostd__now();
    ASSERT_TRUE(toulmin_value_kind_of(exp) == TOULMIN_VALUE_TIME && toulmin_value_as_time(exp) > now &&
                toulmin_value_as_time(exp) <= now + MIN);
    toulmin_value *c = parse(ctx_str(ctx, "access"));
    ASSERT_TRUE(c && mint(c, "user_id", 1) && mstr(c, "email", "a@b.c") && mstr(c, "role", "admin") && mint(c, "org_id", 42));
    toulmin_value_release(c);

    ASSERT_NULL(tangostd_auth_issue_token(ctx, NULL, 0, NULL));
    toulmin_spec *b1[1] = {out("access-token", NULL)}, *b2[1] = {out("expires-at", NULL)};
    ASSERT_TRUE(failed(tangostd_auth_issue_token(ctx, b1, 1, NULL)));
    ASSERT_TRUE(failed(tangostd_auth_issue_token(ctx, b2, 1, NULL)));
    configure("JWT_SECRET", 0, 0, NULL);
    e = tangostd_auth_issue_token(ctx, NULL, 0, NULL);
    ASSERT_TRUE(err_is(e, "auth: AccessTTL not configured"));
    toulmin_error_free(e);
    free_specs(s, 3);
    free_specs(b1, 1);
    free_specs(b2, 1);
    toulmin_map_context_destroy(ctx);
    cleanup_jwt_config();
}

/* TestJWTSecret */
static void test_jwt_secret(void) {
    tangostd__auth_config none = {(char *)"", 0, 0, (char *)""};
    char *got = NULL;
    ASSERT_TRUE(failed(tangostd__auth_jwt_secret(&none, &got)));
    save_env("AUTH_TEST_SECRET");
    tangostd__auth_config c = {(char *)"AUTH_TEST_SECRET", 0, 0, (char *)""};
    setenv("AUTH_TEST_SECRET", "", 1);
    toulmin_error *e = tangostd__auth_jwt_secret(&c, &got);
    ASSERT_TRUE(err_is(e, "auth: AUTH_TEST_SECRET not set"));
    toulmin_error_free(e);
    char s[TANGOSTD__AUTH_MIN_SECRET_LEN + 1];
    memset(s, 's', TANGOSTD__AUTH_MIN_SECRET_LEN - 1);
    s[TANGOSTD__AUTH_MIN_SECRET_LEN - 1] = '\0';
    setenv("AUTH_TEST_SECRET", s, 1);
    e = tangostd__auth_jwt_secret(&c, &got);
    ASSERT_TRUE(err_is(e, "auth: AUTH_TEST_SECRET must be at least 32 bytes"));
    toulmin_error_free(e);
    memset(s, '1', TANGOSTD__AUTH_MIN_SECRET_LEN);
    s[TANGOSTD__AUTH_MIN_SECRET_LEN] = '\0';
    setenv("AUTH_TEST_SECRET", s, 1);
    e = tangostd__auth_jwt_secret(&c, &got);
    ASSERT_TRUE(!e && tangostd_test_str_eq(got, s));
    free(got);
    memset(s, '2', TANGOSTD__AUTH_MIN_SECRET_LEN);
    setenv("AUTH_TEST_SECRET", s, 1);
    toulmin_error_free(tangostd__auth_jwt_secret(&c, &got));
    ASSERT_STR_EQ(got, s);
    free(got);
    restore_env("AUTH_TEST_SECRET");
}

/* TestNewOpaqueToken */
static void test_new_opaque_token(void) {
    toulmin_context *ctx = new_ctx();
    toulmin_spec *s[2] = {out("token", "tok"), out("hash", "h")};
    ASSERT_NULL(tangostd_auth_new_opaque_token(ctx, s, 2, NULL));
    char *tok = ctx_str(ctx, "tok") ? strdup(ctx_str(ctx, "tok")) : NULL;
    bool hex_ok = tok && strlen(tok) == 64 && strspn(tok, "0123456789abcdef") == 64;
    char *want = tok ? tangostd__auth_sha256_hex(tok, strlen(tok)) : NULL;
    ASSERT_TRUE(hex_ok && tangostd_test_str_eq(ctx_str(ctx, "h"), want));
    free(want);
    toulmin_error_free(tangostd_auth_new_opaque_token(ctx, s, 2, NULL));
    ASSERT_FALSE(tangostd_test_str_eq(ctx_str(ctx, "tok"), tok));
    free(tok);
    toulmin_spec *b1[1] = {out("token", NULL)}, *b2[1] = {out("hash", NULL)};
    ASSERT_TRUE(failed(tangostd_auth_new_opaque_token(ctx, b1, 1, NULL)));
    ASSERT_TRUE(failed(tangostd_auth_new_opaque_token(ctx, b2, 1, NULL)));
    free_specs(s, 2);
    free_specs(b1, 1);
    free_specs(b2, 1);
    toulmin_map_context_destroy(ctx);
}

/* TestParseTokenRequiresExp */
static void test_parse_token_requires_exp(void) {
    use_jwt_config();
    char *no_exp = hs_sign(EVP_sha256(), "HS256", "{\"user_id\":1}", test_secret);
    toulmin_value *c = NULL;
    toulmin_error *e = tangostd__auth_parse_token(no_exp, &c);
    ASSERT_TRUE(err_is(e, "token has invalid claims: token is missing required claim: exp claim is required"));
    toulmin_error_free(e);
    free(no_exp);
    cleanup_jwt_config();
}

/* TestParseToken */
static void test_parse_token(void) {
    use_jwt_config();
    toulmin_value *sc = toulmin_value_map();
    toulmin_value_map_set(sc, "role", toulmin_value_string("admin"));
    char *tok = sign(MIN, "AccessTTL", sc, NULL);
    toulmin_value_release(sc);
    toulmin_value *c = parse(tok);
    ASSERT_TRUE(c && mstr(c, "role", "admin"));
    toulmin_value_release(c);

    char *exp_payload = tangostd__sprintf("{\"exp\":%lld}", (long long)(tangostd__now() / SEC - 60));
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
        toulmin_value *x = NULL;
        toulmin_error *e = tangostd__auth_parse_token(bad[i], &x);
        ASSERT_TRUE(e != NULL && x == NULL);
        /* 메시지가 golang-jwt와 같은지(만료 초는 경계에서 1초 어긋날 수 있어 접두만) */
        if (i == 0) ASSERT_TRUE(err_prefix(e, want[0]));
        else if (i == 3) ASSERT_TRUE(err_prefix(e, "token has invalid claims: token is expired by 1m"));
        else if (!err_is(e, want[i])) { fprintf(stderr, "got %s\n", toulmin_error_message(e)); ASSERT_TRUE(false); }
        toulmin_error_free(e);
        free(bad[i]);
    }

    tangostd_auth_configure(NULL);
    ASSERT_TRUE(failed(tangostd__auth_parse_token(tok, &c)));
    free(tok);
    cleanup_jwt_config();
}

/* TestRefreshRotate */
static void test_refresh_rotate(void) {
    use_jwt_config();
    toulmin_context *ctx = new_ctx();
    toulmin_value *claims = toulmin_value_map();
    toulmin_value_map_set(claims, "user_id", toulmin_value_int(9007199254740993LL));
    toulmin_value_map_set(claims, "role", toulmin_value_string("admin"));
    toulmin_value_map_set(claims, "org_id", toulmin_value_int(42));
    static const char *names[6] = {"claims", "old-hash", "access-token", "refresh-token", "refresh-hash", "expires-at"};
    static const char *paths[6] = {"claims", "old", "access", "refresh", "refresh-hash", "exp"};
    toulmin_spec *outs[6];
    for (int i = 0; i < 6; i++) outs[i] = out(names[i], paths[i]);
    char *tok = sign(2 * HOUR, "RefreshTTL", claims, NULL);

    ASSERT_TRUE(failed(tangostd_auth_refresh_rotate(ctx, NULL, 0, NULL)));
    toulmin_spec *g[1] = {in_str("refresh-token", "garbage.not.jwt")};
    toulmin_error *e = tangostd_auth_refresh_rotate(ctx, g, 1, NULL);
    ASSERT_TRUE(err_prefix(e, "auth: verify refresh token:"));
    toulmin_error_free(e);
    char *access0 = sign(MIN, "AccessTTL", claims, NULL);
    toulmin_spec *a0[1] = {in_str("refresh-token", access0)};
    e = tangostd_auth_refresh_rotate(ctx, a0, 1, NULL);
    ASSERT_TRUE(err_is(e, "auth: access token used as refresh token"));
    toulmin_error_free(e);

    /* 정상 경로 */
    toulmin_spec *s[7] = {in_str("refresh-token", tok)};
    for (int i = 0; i < 6; i++) s[i + 1] = outs[i];
    e = tangostd_auth_refresh_rotate(ctx, s, 7, NULL);
    ASSERT_NULL(e);
    toulmin_error_free(e);
    toulmin_value *c = ctx_get(ctx, "claims");
    ASSERT_TRUE(toulmin_value_len(c) == 3 && mint(c, "user_id", 9007199254740993LL) && mint(c, "org_id", 42) &&
                mstr(c, "role", "admin"));
    char *old_h = tangostd__auth_refresh_token_hash(tok);
    ASSERT_STR_EQ(ctx_str(ctx, "old"), old_h);
    free(old_h);
    const char *new_refresh = ctx_str(ctx, "refresh");
    char *nh = tangostd__auth_refresh_token_hash(new_refresh);
    ASSERT_TRUE(new_refresh && strcmp(new_refresh, tok) != 0 && tangostd_test_str_eq(ctx_str(ctx, "refresh-hash"), nh));
    free(nh);
    toulmin_value *exp = ctx_get(ctx, "exp");
    ASSERT_TRUE(toulmin_value_kind_of(exp) == TOULMIN_VALUE_TIME && toulmin_value_as_time(exp) >= tangostd__now() + 59 * MIN);
    toulmin_value *ac = parse(ctx_str(ctx, "access"));
    ASSERT_TRUE(ac && mint(ac, "user_id", 9007199254740993LL) && mget(ac, "typ") == NULL);
    toulmin_value_release(ac);
    toulmin_value *rc = parse(new_refresh);
    ASSERT_TRUE(rc && mint(rc, "org_id", 42) && mstr(rc, "typ", "refresh"));
    toulmin_value_release(rc);

    /* 출력마다 실패 */
    for (int i = 0; i < 6; i++) {
        toulmin_spec *b[7];
        memcpy(b, s, sizeof b);
        b[i + 1] = out(names[i], NULL);
        if (!failed(tangostd_auth_refresh_rotate(ctx, b, 7, NULL))) {
            fprintf(stderr, "expected output error for %s\n", names[i]);
            ASSERT_TRUE(false);
        }
        toulmin_spec_free(b[i + 1]);
    }

    /* 서명 실패: 발급 뒤 TTL이 빠짐 */
    configure("JWT_SECRET", 0, HOUR, NULL);
    e = tangostd_auth_refresh_rotate(ctx, s, 1, NULL);
    ASSERT_TRUE(err_prefix(e, "auth: issue access token:"));
    toulmin_error_free(e);
    configure("JWT_SECRET", MIN, 0, NULL);
    e = tangostd_auth_refresh_rotate(ctx, s, 1, NULL);
    ASSERT_TRUE(err_prefix(e, "auth: issue refresh token:"));
    toulmin_error_free(e);

    toulmin_spec_free(s[0]);
    toulmin_spec_free(g[0]);
    toulmin_spec_free(a0[0]);
    free_specs(outs, 6);
    free(tok);
    free(access0);
    toulmin_value_release(claims);
    toulmin_map_context_destroy(ctx);
    cleanup_jwt_config();
}

/* TestRefreshTokenHash */
static void test_refresh_token_hash(void) {
    char *h = tangostd__auth_refresh_token_hash("");
    ASSERT_STR_EQ(h, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    free(h);
    char *a = tangostd__auth_refresh_token_hash("a"), *b = tangostd__auth_refresh_token_hash("b");
    ASSERT_FALSE(tangostd_test_str_eq(a, b));
    free(a); free(b);
}

/* TestRefreshToken */
static void test_refresh_token(void) {
    use_jwt_config();
    toulmin_context *ctx = new_ctx();
    toulmin_value *cl = toulmin_value_map();
    toulmin_value_map_set(cl, "user_id", toulmin_value_int(7));
    toulmin_spec *s[4] = {in_val("claims", cl), out("refresh-token", "r"), out("expires-at", "r-exp"), out("hash", "r-hash")};
    ASSERT_NULL(tangostd_auth_refresh_token(ctx, s, 4, NULL));
    const char *tok = ctx_str(ctx, "r");
    char *h = tangostd__auth_refresh_token_hash(tok);
    ASSERT_STR_EQ(ctx_str(ctx, "r-hash"), h);
    free(h);
    toulmin_value *exp = ctx_get(ctx, "r-exp");
    ASSERT_TRUE(toulmin_value_kind_of(exp) == TOULMIN_VALUE_TIME && toulmin_value_as_time(exp) >= tangostd__now() + 59 * MIN);
    toulmin_value *c = parse(tok);
    ASSERT_TRUE(c && mint(c, "user_id", 7));
    toulmin_value_release(c);

    toulmin_spec *b1[1] = {out("refresh-token", NULL)}, *b2[1] = {out("expires-at", NULL)}, *b3[1] = {out("hash", NULL)};
    ASSERT_TRUE(failed(tangostd_auth_refresh_token(ctx, b1, 1, NULL)));
    ASSERT_TRUE(failed(tangostd_auth_refresh_token(ctx, b2, 1, NULL)));
    ASSERT_TRUE(failed(tangostd_auth_refresh_token(ctx, b3, 1, NULL)));
    configure("JWT_SECRET", MIN, 0, NULL);
    toulmin_error *e = tangostd_auth_refresh_token(ctx, NULL, 0, NULL);
    ASSERT_TRUE(err_is(e, "auth: RefreshTTL not configured"));
    toulmin_error_free(e);
    free_specs(s, 4);
    free_specs(b1, 1);
    free_specs(b2, 1);
    free_specs(b3, 1);
    toulmin_map_context_destroy(ctx);
    cleanup_jwt_config();
}

/* TestSignToken */
static void test_sign_token(void) {
    use_jwt_config();
    int64_t before = tangostd__now();
    toulmin_value *sc = sample_claim(5, "", "", 0);
    int64_t exp = 0;
    char *tok = sign(MIN, "AccessTTL", sc, &exp);
    ASSERT_TRUE(tok && tok[0]);
    ASSERT_TRUE(exp >= before + MIN && exp <= tangostd__now() + MIN);
    toulmin_value *c = tok ? parse(tok) : NULL;
    ASSERT_TRUE(c && mint(c, "user_id", 5) && mint(c, "exp", exp / SEC));
    const char *jti = toulmin_value_as_string(mget(c, "jti"), NULL);
    ASSERT_TRUE(jti && strlen(jti) == 32);
    toulmin_value_release(c);
    char *tok2 = sign(MIN, "AccessTTL", sc, NULL);
    ASSERT_FALSE(tangostd_test_str_eq(tok, tok2));
    free(tok); free(tok2);

    tangostd__auth_config empty = {(char *)"", 0, 0, (char *)""};
    char *t = NULL;
    ASSERT_TRUE(failed(tangostd__auth_sign_token(&empty, MIN, "AccessTTL", NULL, &t, &exp)));
    tangostd__auth_config cfg = cur();
    toulmin_error *e = tangostd__auth_sign_token(&cfg, 0, "RefreshTTL", NULL, &t, &exp);
    ASSERT_TRUE(err_is(e, "auth: RefreshTTL not configured"));
    toulmin_error_free(e);
    toulmin_value *scalar = toulmin_value_string("scalar");
    e = tangostd__auth_sign_token(&cfg, MIN, "AccessTTL", scalar, &t, &exp);
    ASSERT_TRUE(err_prefix(e, "auth: marshal claims:"));
    toulmin_error_free(e);
    toulmin_value_release(scalar);
    tangostd__auth_config_free(&cfg);
    toulmin_value_release(sc);
    cleanup_jwt_config();
}

/* TestSignTokenTyp */
static void test_sign_token_typ(void) {
    use_jwt_config();
    char *access = sign(MIN, "AccessTTL", NULL, NULL);
    char *refresh = sign(HOUR, "RefreshTTL", NULL, NULL);
    toulmin_value *ac = parse(access), *rc = parse(refresh);
    ASSERT_TRUE(ac && mget(ac, "typ") == NULL && !toulmin_value_map_get(ac, "typ", &(toulmin_value *){NULL}));
    ASSERT_TRUE(rc && mstr(rc, "typ", "refresh"));
    toulmin_value_release(ac);
    toulmin_value_release(rc);
    free(access);
    free(refresh);
    cleanup_jwt_config();
}

/* TestVerifyPassword */
static void test_verify_password(void) {
    toulmin_context *ctx = new_ctx();
    char setting[CRYPT_GENSALT_OUTPUT_SIZE];
    crypt_gensalt_rn("$2a$", 4, NULL, 0, setting, (int)sizeof setting); /* bcrypt.MinCost */
    struct crypt_data *d = calloc(1, sizeof *d);
    char *hash = strdup(crypt_rn("s3cret", setting, d, (int)sizeof *d));
    free(d);
    struct { toulmin_value *h; toulmin_value *p; double want; const char *msg; bool no_hash; } cases[] = {
        {toulmin_value_string(hash), toulmin_value_string("s3cret"), 1, NULL, false},
        {toulmin_value_string(hash), toulmin_value_string("wrong"), -1,
         "crypto/bcrypt: hashedPassword is not the hash of the given password", false},
        {toulmin_value_string(TANGOSTD_AUTH_DUMMY_HASH), toulmin_value_string("anything"), -1, "", false},
        {toulmin_value_string("short"), toulmin_value_string("x"), -1,
         "crypto/bcrypt: hashedSecret too short to be a bcrypted password", false},
        {NULL, toulmin_value_string("x"), -1, NULL, true},                       /* missing hash */
        {toulmin_value_string(""), toulmin_value_string("dummy"), -1, NULL, true}, /* empty hash */
        {toulmin_value_int(42), toulmin_value_string("x"), -1, "", false},         /* mistyped hash */
        {toulmin_value_string(hash), NULL, -1, "", false},                         /* missing password */
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        toulmin_spec *s[2];
        size_t n = 0;
        if (cases[i].h) s[n++] = in_val("password-hash", cases[i].h);
        if (cases[i].p) s[n++] = in_val("password", cases[i].p);
        double v = 0;
        void *ev = NULL;
        ASSERT_TRUE(tangostd_auth_verify_password(ctx, s, n, NULL, &v, &ev) == TOULMIN_OK);
        toulmin_error *err = ev ? toulmin_value_as_error(ev) : NULL;
        bool ok = v == cases[i].want;
        if (cases[i].want == 1) ok = ok && ev == NULL;
        else if (cases[i].no_hash) ok = ok && toulmin_error_as(err, TANGOSTD_AUTH_ERR_NO_PASSWORD_HASH) != NULL &&
                                        strcmp(toulmin_error_message(err), "auth: no password hash") == 0;
        else {
            ok = ok && err != NULL && toulmin_error_as(err, TANGOSTD_AUTH_ERR_NO_PASSWORD_HASH) == NULL;
            if (cases[i].msg && cases[i].msg[0]) ok = ok && strcmp(toulmin_error_message(err), cases[i].msg) == 0;
        }
        if (!ok) { fprintf(stderr, "verify case %zu: %g %s\n", i, v, toulmin_error_message(err)); ASSERT_TRUE(false); }
        else ASSERT_TRUE(true);
        toulmin_value_release(ev);
        free_specs(s, n);
    }
    free(hash);
    toulmin_map_context_destroy(ctx);
}

/* TestVerifyTokenRefusesRefresh */
static void test_verify_token_refuses_refresh(void) {
    use_jwt_config();
    toulmin_value *sc = sample_claim(9, "", "", 0);
    char *access = sign(MIN, "AccessTTL", sc, NULL);
    char *refresh = sign(HOUR, "RefreshTTL", sc, NULL);
    toulmin_value_release(sc);
    toulmin_context *ctx = new_ctx();
    toulmin_spec *o = out("claims", "me");
    toulmin_spec *a[2] = {in_str("token", access), o}, *r[2] = {in_str("token", refresh), o};
    ASSERT_NULL(tangostd_auth_verify_token(ctx, a, 2, NULL));
    toulmin_error *e = tangostd_auth_verify_token(ctx, r, 2, NULL);
    ASSERT_TRUE(err_is(e, "auth: refresh token used as access token"));
    toulmin_error_free(e);
    toulmin_spec_free(a[0]);
    free_specs(r, 2);
    free(access);
    free(refresh);
    toulmin_map_context_destroy(ctx);
    cleanup_jwt_config();
}

/* TestVerifyToken */
static void test_verify_token(void) {
    use_jwt_config();
    toulmin_value *sc = sample_claim(9, "", "user", 0);
    char *tok = sign(MIN, "AccessTTL", sc, NULL);
    toulmin_value_release(sc);
    toulmin_context *ctx = new_ctx();
    toulmin_spec *in = in_str("token", tok);
    toulmin_spec *s[2] = {in, out("claims", "me")};
    ASSERT_NULL(tangostd_auth_verify_token(ctx, s, 2, NULL));
    toulmin_value *c = ctx_get(ctx, "me");
    ASSERT_TRUE(toulmin_value_kind_of(c) == TOULMIN_VALUE_MAP && mint(c, "user_id", 9) && mstr(c, "role", "user"));

    ASSERT_TRUE(failed(tangostd_auth_verify_token(ctx, NULL, 0, NULL)));
    toulmin_spec *g[1] = {in_str("token", "garbage.not.jwt")};
    ASSERT_TRUE(failed(tangostd_auth_verify_token(ctx, g, 1, NULL)));
    toulmin_spec *b[2] = {in, out("claims", NULL)};
    ASSERT_TRUE(failed(tangostd_auth_verify_token(ctx, b, 2, NULL)));
    free_specs(s, 2);
    toulmin_spec_free(g[0]);
    toulmin_spec_free(b[1]);
    free(tok);
    toulmin_map_context_destroy(ctx);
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
