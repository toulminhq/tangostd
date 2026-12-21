#define _POSIX_C_SOURCE 200809L
#include <tangstd/crypto.h>

#include <stdlib.h>

#include "../../src/crypto/crypto_internal.h"
#include "../../src/internal/internal.h"
#include "test.h"

#define KEY "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"

static tangine_spec *in_str(const char *name, const char *v) { return tangine_in_spec_value(name, tangine_value_string(v)); }
static tangine_spec *in_path(const char *name, const char *p) { return tangine_in_spec_path(name, &p, 1); }
static tangine_spec *out_path(const char *name, const char *p) { return tangine_out_spec(name, &p, 1); }

static tangine_context *new_ctx(void) {
    tangine_context *ctx = tangine_map_context_create();
    tangine_map_context_set_value_destructor(ctx, tangine_value_release);
    return ctx;
}

static void free_specs(tangine_spec **s, size_t n) {
    for (size_t i = 0; i < n; i++) tangine_spec_free(s[i]);
}

/* ctx[key]의 문자열(차용). 문자열이 아니면 NULL. */
static const char *ctx_str(tangine_context *ctx, const char *key) {
    return tangine_value_as_string(ctx->get(ctx, key), NULL);
}

/* do가 오류를 내면 true(오류는 놓는다) */
static bool fails(tangine_error *e) {
    bool f = e != NULL;
    tangine_error_free(e);
    return f;
}

/* TestFuncs */
static void test_funcs(void) {
    tangine_error *e = tangine_registry_check(&tangstd_crypto_funcs, "src/crypto");
    if (e) fprintf(stderr, "%s\n", tangine_error_message(e));
    ASSERT_NULL(e);
    tangine_error_free(e);
}

/* 0 nonce(Go 시험의 make([]byte, 12))로 Go gcm.Seal과 같은 값을 만든다. */
static int zero_nonce(unsigned char *p, size_t n) {
    for (size_t i = 0; i < n; i++) p[i] = 0;
    return 0;
}
static tangine_error *zero_rand(unsigned char *p, size_t n) { zero_nonce(p, n); return NULL; }
static tangine_error *seq_rand(unsigned char *p, size_t n) {
    for (size_t i = 0; i < n; i++) p[i] = (unsigned char)i;
    return NULL;
}
static tangine_error *empty_rand(unsigned char *p, size_t n) { (void)p; (void)n; return tangine_errorf("EOF"); }

/* Encrypt로 ciphertext를 만든다(호출자 free) */
static char *encrypt_with(const char *plaintext, tangine_error *(*hook)(unsigned char *, size_t)) {
    tangine_context *ctx = new_ctx();
    tangine_spec *s[3] = {in_str("plaintext", plaintext), in_str("key", KEY), out_path("ciphertext", "c")};
    tangstd__crypto_rand_hook = hook;
    tangine_error *e = tangstd_crypto_encrypt(ctx, s, 3, NULL);
    tangstd__crypto_rand_hook = NULL;
    char *out = (!e && ctx_str(ctx, "c")) ? strdup(ctx_str(ctx, "c")) : NULL;
    tangine_error_free(e);
    free_specs(s, 3);
    tangine_map_context_destroy(ctx);
    return out;
}

/* TestDecrypt */
static void test_decrypt(void) {
    char *good = encrypt_with("secret", zero_rand);
    char *tampered = NULL;
    ASSERT_NOT_NULL(good);
    {
        /* Go의 append(gcm.Seal(...), 0): 끝에 0 바이트를 더한다 */
        size_t n;
        unsigned char *raw = tangstd__base64_decode(good, strlen(good), TANGSTD__B64_STD, &n);
        unsigned char *more = malloc(n + 1);
        memcpy(more, raw, n);
        more[n] = 0;
        tampered = tangstd__base64_encode(more, n + 1, TANGSTD__B64_STD);
        free(raw);
        free(more);
    }
    tangine_context *ctx = new_ctx();
    tangine_spec *s[3] = {in_str("ciphertext", good), in_str("key", KEY), out_path("plaintext", "p")};
    tangine_error *e = tangstd_crypto_decrypt(ctx, s, 3, NULL);
    ASSERT_NULL(e);
    ASSERT_STR_EQ(ctx_str(ctx, "p"), "secret");
    tangine_error_free(e);
    free_specs(s, 3);

    char *short_ct = tangstd__base64_encode("abc", 3, TANGSTD__B64_STD);
    const char *cases[][2] = {
        {NULL, KEY},
        {good, NULL},
        {"!!!", KEY},
        {good, "zz"},
        {good, "0011"},
        {short_ct, KEY},
        {tampered, KEY},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        tangine_spec *cs[2];
        size_t n = 0;
        if (cases[i][0]) cs[n++] = in_str("ciphertext", cases[i][0]);
        if (cases[i][1]) cs[n++] = in_str("key", cases[i][1]);
        e = tangstd_crypto_decrypt(ctx, cs, n, NULL);
        if (!e) fprintf(stderr, "case %zu: want error\n", i);
        ASSERT_NOT_NULL(e);
        tangine_error_free(e);
        free_specs(cs, n);
    }
    free(short_ct);
    free(tampered);
    free(good);
    tangine_map_context_destroy(ctx);
}

/* Go와 같은 바이트 형식: Go가 nonce 00..0b, key KEY, "secret"으로 만든 값을 풀고 똑같이 만든다. */
static void test_go_interop(void) {
    const char *go = "AAECAwQFBgcICQoL8mH5b2OTJIhxDiMSuIPQMxGWcH4Uxw==";
    char *mine = encrypt_with("secret", seq_rand);
    ASSERT_STR_EQ(mine, go);
    free(mine);
    tangine_context *ctx = new_ctx();
    tangine_spec *s[3] = {in_str("ciphertext", go), in_str("key", KEY), out_path("plaintext", "p")};
    tangine_error *e = tangstd_crypto_decrypt(ctx, s, 3, NULL);
    ASSERT_NULL(e);
    ASSERT_STR_EQ(ctx_str(ctx, "p"), "secret");
    tangine_error_free(e);
    free_specs(s, 3);
    tangine_map_context_destroy(ctx);
}

/* Go와 같은 오류 메시지 */
static void test_error_messages(void) {
    struct { const char *ct, *key, *want; } cases[] = {
        {"!!!", KEY, "illegal base64 data at input byte 0"},
        {"abc", KEY, "illegal base64 data at input byte 0"},
        {"YWJj=", KEY, "illegal base64 data at input byte 4"},
        {"YQ==YQ==", KEY, "illegal base64 data at input byte 4"},
        {"YWJjZA", KEY, "illegal base64 data at input byte 4"},
        {"YWJj", "zz", "encoding/hex: invalid byte: U+007A 'z'"},
        {"YWJj", "001", "encoding/hex: odd length hex string"},
        {"YWJj", "\x01" "a", "encoding/hex: invalid byte: U+0001"},
        {"YWJj", "\xe9" "a", "encoding/hex: invalid byte: U+00E9 '\xc3\xa9'"},
        {"YWJj", "0001", "crypto/aes: invalid key size 2"},
        {"YWJj", KEY, "ciphertext too short"},
        {"AAECAwQFBgcICQoL", KEY, "cipher: message authentication failed"},
    };
    tangine_context *ctx = new_ctx();
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        tangine_spec *s[2] = {in_str("ciphertext", cases[i].ct), in_str("key", cases[i].key)};
        tangine_error *e = tangstd_crypto_decrypt(ctx, s, 2, NULL);
        if (!e || strcmp(tangine_error_message(e), cases[i].want) != 0)
            fprintf(stderr, "case %zu: got %s\n", i, tangine_error_message(e));
        ASSERT_STR_EQ(tangine_error_message(e), cases[i].want);
        tangine_error_free(e);
        free_specs(s, 2);
    }
    tangine_map_context_destroy(ctx);
}

/* TestEncrypt */
static void test_encrypt(void) {
    tangine_context *ctx = new_ctx();
    tangine_spec *s[3] = {in_str("plaintext", "hello"), in_str("key", KEY), out_path("ciphertext", "c")};
    tangine_error *e = tangstd_crypto_encrypt(ctx, s, 3, NULL);
    ASSERT_NULL(e);
    ASSERT_TRUE(ctx_str(ctx, "c") && ctx_str(ctx, "c")[0] != '\0');
    tangine_error_free(e);
    free_specs(s, 3);

    tangine_spec *d[3] = {in_path("ciphertext", "c"), in_str("key", KEY), out_path("plaintext", "p")};
    e = tangstd_crypto_decrypt(ctx, d, 3, NULL);
    ASSERT_NULL(e);
    ASSERT_STR_EQ(ctx_str(ctx, "p"), "hello");
    tangine_error_free(e);
    free_specs(d, 3);

    ASSERT_TRUE(fails(tangstd_crypto_encrypt(ctx, NULL, 0, NULL)));
    tangine_spec *b1[1] = {in_str("plaintext", "x")};
    ASSERT_TRUE(fails(tangstd_crypto_encrypt(ctx, b1, 1, NULL)));
    free_specs(b1, 1);
    tangine_spec *b2[2] = {in_str("plaintext", "x"), in_str("key", "zz")};
    ASSERT_TRUE(fails(tangstd_crypto_encrypt(ctx, b2, 2, NULL)));
    free_specs(b2, 2);
    tangine_spec *b3[2] = {in_str("plaintext", "x"), in_str("key", "0011")};
    ASSERT_TRUE(fails(tangstd_crypto_encrypt(ctx, b3, 2, NULL)));
    free_specs(b3, 2);

    /* rand.Reader = strings.NewReader("") */
    tangine_spec *b4[2] = {in_str("plaintext", "x"), in_str("key", KEY)};
    tangstd__crypto_rand_hook = empty_rand;
    ASSERT_TRUE(fails(tangstd_crypto_encrypt(ctx, b4, 2, NULL)));
    tangstd__crypto_rand_hook = NULL;
    free_specs(b4, 2);
    tangine_map_context_destroy(ctx);
}

/* TestGenerateOTP */
static void test_generate_otp(void) {
    tangine_context *ctx = new_ctx();
    tangine_spec *s[4] = {in_str("issuer", "ACME"), in_str("account-name", "user@example.com"),
                          out_path("secret", "s"), out_path("url", "u")};
    tangine_error *e = tangstd_crypto_generate_otp(ctx, s, 4, NULL);
    ASSERT_NULL(e);
    tangine_error_free(e);
    const char *sec = ctx_str(ctx, "s"), *u = ctx_str(ctx, "u");
    ASSERT_TRUE(sec && strlen(sec) == 32);
    ASSERT_TRUE(u && strncmp(u, "otpauth://totp/", 15) == 0);
    if (sec && u) {
        char want[256];
        snprintf(want, sizeof want, "otpauth://totp/ACME:user@example.com?algorithm=SHA1&digits=6&issuer=ACME&period=30&secret=%s", sec);
        ASSERT_STR_EQ(u, want);
    }

    /* 바깥 경우: 빈 입력, account-name 없음, 빈 issuer, 경로 없는 OutSpec */
    tangine_spec *b1[1] = {in_str("issuer", "ACME")};
    tangine_spec *b2[2] = {in_str("issuer", ""), in_str("account-name", "user@example.com")};
    tangine_spec *b3[3] = {in_str("issuer", "ACME"), in_str("account-name", "user@example.com"), tangine_out_spec("secret", NULL, 0)};
    ASSERT_TRUE(fails(tangstd_crypto_generate_otp(ctx, NULL, 0, NULL)));
    ASSERT_TRUE(fails(tangstd_crypto_generate_otp(ctx, b1, 1, NULL)));
    ASSERT_TRUE(fails(tangstd_crypto_generate_otp(ctx, b2, 2, NULL)));
    ASSERT_TRUE(fails(tangstd_crypto_generate_otp(ctx, b3, 3, NULL)));
    free_specs(b1, 1);
    free_specs(b2, 2);
    free_specs(b3, 3);
    free_specs(s, 4);

    /* Go totp.Generate와 같은 URL(고정 난수 0..19, 이스케이프) */
    tangine_spec *g[4] = {in_str("issuer", "AC ME/x"), in_str("account-name", "user@example.com"),
                          out_path("secret", "s"), out_path("url", "u")};
    tangstd__crypto_rand_hook = seq_rand;
    e = tangstd_crypto_generate_otp(ctx, g, 4, NULL);
    tangstd__crypto_rand_hook = NULL;
    ASSERT_NULL(e);
    tangine_error_free(e);
    ASSERT_STR_EQ(ctx_str(ctx, "s"), "AAAQEAYEAUDAOCAJBIFQYDIOB4IBCEQT");
    ASSERT_STR_EQ(ctx_str(ctx, "u"), "otpauth://totp/AC%20ME/x:user@example.com?algorithm=SHA1&digits=6&issuer=AC%20ME%2Fx"
                                     "&period=30&secret=AAAQEAYEAUDAOCAJBIFQYDIOB4IBCEQT");
    free_specs(g, 4);

    tangine_spec *ge[2] = {in_str("issuer", "ACME"), in_str("account-name", "")};
    e = tangstd_crypto_generate_otp(ctx, ge, 2, NULL);
    ASSERT_STR_EQ(tangine_error_message(e), "AccountName must be set");
    tangine_error_free(e);
    free_specs(ge, 2);
    tangine_map_context_destroy(ctx);
}

/* totp.GenerateCode와 같은 코드 (Go 값, t = 1700000000) */
static void test_totp_code(void) {
    struct { const char *secret, *code; } cases[] = {
        {"JBSWY3DPEHPK3PXP", "324550"},
        {" jbswy3dpehpk3pxp ", "324550"},
        {"GEZDGNBVGY3TQOJQ", "017492"},
        {"AB", "501315"},
        {"A", NULL},
        {"ABC", NULL},
        {"AB=CDEFG", NULL},
        {"1BSWY3DP", NULL},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        char code[7];
        bool ok = tangstd__crypto_totp_code(cases[i].secret, 1700000000, code);
        if (cases[i].code) ASSERT_TRUE(ok && strcmp(code, cases[i].code) == 0);
        else ASSERT_FALSE(ok);
    }
    /* RFC 6238 부록 B (SHA1, T = 59 → 94287082의 끝 6자리) */
    char code[7];
    ASSERT_TRUE(tangstd__crypto_totp_code("GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ", 59, code) && strcmp(code, "287082") == 0);
    ASSERT_TRUE(tangstd__crypto_totp_code("GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ", 1111111109, code) && strcmp(code, "081804") == 0);
}

/* TestVerifyOTP */
static void test_verify_otp(void) {
    const char *secret = "JBSWY3DPEHPK3PXP";
    char code[7];
    ASSERT_TRUE(tangstd__crypto_totp_code(secret, tangstd__now() / 1000000000, code));
    tangine_context *ctx = new_ctx();
    tangine_spec *s[2] = {in_str("code", code), in_str("secret", secret)};
    double v = 0;
    void *ev = NULL;
    ASSERT_TRUE(tangstd_crypto_verify_otp(ctx, s, 2, NULL, &v, &ev) == TANGINE_OK);
    ASSERT_TRUE(v == 1 && ev == NULL);
    tangine_value_release(ev);

    tangine_spec *b1[1] = {in_str("code", code)};
    tangine_spec *b2[2] = {in_str("code", "abcdef"), in_str("secret", secret)};
    struct { tangine_spec **s; size_t n; } bad[] = {{NULL, 0}, {b1, 1}, {b2, 2}};
    for (size_t i = 0; i < 3; i++) {
        v = 0;
        ev = NULL;
        tangstd_crypto_verify_otp(ctx, bad[i].s, bad[i].n, NULL, &v, &ev);
        ASSERT_TRUE(v == -1 && ev != NULL);
        if (i == 2) ASSERT_STR_EQ(tangine_error_message(tangine_value_as_error(ev)), "invalid OTP code");
        tangine_value_release(ev);
    }
    free_specs(s, 2);
    free_specs(b1, 1);
    free_specs(b2, 2);
    tangine_map_context_destroy(ctx);
}

/* TestHashToken */
static void test_hash_token(void) {
    tangine_context *ctx = new_ctx();
    tangine_spec *s[2] = {in_str("token", "abc"), out_path("hash", "h")};
    tangine_error *e = tangstd_crypto_hash_token(ctx, s, 2, NULL);
    ASSERT_NULL(e);
    tangine_error_free(e);
    ASSERT_STR_EQ(ctx_str(ctx, "h"), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    ASSERT_TRUE(fails(tangstd_crypto_hash_token(ctx, NULL, 0, NULL)));
    free_specs(s, 2);
    tangine_map_context_destroy(ctx);
}

void run_tests(void) {
    test_funcs();
    test_decrypt();
    test_go_interop();
    test_error_messages();
    test_encrypt();
    test_generate_otp();
    test_totp_code();
    test_verify_otp();
    test_hash_token();
}
