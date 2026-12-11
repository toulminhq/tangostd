#define _POSIX_C_SOURCE 200809L
#include <tangostd/mfa.h>

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include <openssl/evp.h>
#include <openssl/hmac.h>

#include "../../src/internal/internal.h"
#include "../../src/mfa/mfa_internal.h"
#include "test.h"

/* --- 시험 도우미 (Go test_*_test.go 대응) --- */

#define N(a) (sizeof(a) / sizeof((a)[0]))
#define TEST_KEY_ENV "TANGOSTD_MFA_TEST_KEY"
#define TEST_KEY "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f"

typedef toulmin_error *(*do_fn)(toulmin_context *, toulmin_spec *const *, size_t, void *);

static toulmin_spec *in_str(const char *name, const char *s) { return toulmin_in_spec_value(name, toulmin_value_string(s)); }
static toulmin_spec *in_int(const char *name, int64_t i) { return toulmin_in_spec_value(name, toulmin_value_int(i)); }
static toulmin_spec *out(const char *name) { return toulmin_out_spec(name, &name, 1); }
static toulmin_spec *bad_out(const char *name) { return toulmin_out_spec(name, NULL, 0); }

static toulmin_context *new_ctx(void) {
    toulmin_context *ctx = toulmin_map_context_create();
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    return ctx;
}

/* keySpecs(rest...): s[0..1] = key-env, domain, 뒤에 rest. 길이를 돌려준다. */
static size_t key_specs(toulmin_spec **s, toulmin_spec *const *rest, size_t n) {
    s[0] = in_str("key-env", TEST_KEY_ENV);
    s[1] = in_str("domain", "nisabit");
    for (size_t i = 0; i < n; i++) s[2 + i] = rest[i];
    return 2 + n;
}
static void free_specs(toulmin_spec **s, size_t n) {
    for (size_t i = 0; i < n; i++) toulmin_spec_free(s[i]);
}

/* all에서 하나씩 빼고 부르면 모두 오류여야 한다(missingInputs) */
static void missing_inputs(do_fn fn, toulmin_spec **all, size_t n, const char *label) {
    for (size_t i = 0; i < n; i++) {
        toulmin_spec *s[16];
        size_t m = 0;
        for (size_t j = 0; j < n; j++)
            if (j != i) s[m++] = all[j];
        toulmin_context *ctx = new_ctx();
        toulmin_error *err = fn(ctx, s, m, NULL);
        if (!err) fprintf(stderr, "  %s: expected error without %s\n", label, toulmin_in_spec_name(all[i]));
        ASSERT_NOT_NULL(err);
        toulmin_error_free(err);
        toulmin_map_context_destroy(ctx);
    }
}

static const char *ctx_str(toulmin_context *ctx, const char *key) {
    return toulmin_value_as_string(ctx->get(ctx, key), NULL);
}

/* TestFuncs */
static void test_funcs(void) {
    toulmin_error *e = toulmin_registry_check(&tangostd_mfa_funcs, "src/mfa");
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    toulmin_error_free(e);
}

/* TestBackupCodes */
static void test_backup_codes(void) {
    setenv(TEST_KEY_ENV, TEST_KEY, 1);
    toulmin_context *ctx = new_ctx();
    toulmin_spec *rest[] = {in_int("user-id", 5), out("codes"), out("hashes")};
    toulmin_spec *s[8];
    size_t n = key_specs(s, rest, N(rest));
    toulmin_error *err = tangostd_mfa_generate_backup_codes(ctx, s, n, NULL);
    ASSERT_NULL(err);
    toulmin_error_free(err);
    free_specs(s, n);
    toulmin_value *codes = ctx->get(ctx, "codes"), *hashes = ctx->get(ctx, "hashes");
    ASSERT_TRUE(toulmin_value_len(codes) == 10 && toulmin_value_len(hashes) == 10);
    for (size_t i = 0; i < toulmin_value_len(codes) && i < toulmin_value_len(hashes); i++) {
        const char *code = toulmin_value_as_string(toulmin_value_list_at(codes, i), NULL);
        const char *want = toulmin_value_as_string(toulmin_value_list_at(hashes, i), NULL);
        bool dup = false;
        for (size_t j = 0; j < i; j++)
            dup = dup || strcmp(code, toulmin_value_as_string(toulmin_value_list_at(codes, j), NULL)) == 0;
        ASSERT_TRUE(strlen(code) == 11 && code[5] == '-' && !dup);
        /* 대소문자·공백을 무시한다 */
        char typed[32];
        size_t k = 0;
        typed[k++] = ' ';
        for (const char *p = code; *p; p++) typed[k++] = (char)toupper((unsigned char)*p);
        typed[k++] = '\t';
        typed[k] = '\0';
        toulmin_spec *r1[] = {in_int("user-id", 5), in_str("code", typed), out("hash")};
        n = key_specs(s, r1, N(r1));
        err = tangostd_mfa_hash_backup_code(ctx, s, n, NULL);
        ASSERT_NULL(err);
        toulmin_error_free(err);
        free_specs(s, n);
        ASSERT_STR_EQ(ctx_str(ctx, "hash"), want);
        /* 사용자에 묶인다 */
        toulmin_spec *r2[] = {in_int("user-id", 6), in_str("code", code), out("hash")};
        n = key_specs(s, r2, N(r2));
        toulmin_error_free(tangostd_mfa_hash_backup_code(ctx, s, n, NULL));
        free_specs(s, n);
        ASSERT_FALSE(tangostd_test_str_eq(ctx_str(ctx, "hash"), want));
    }
    toulmin_spec *gen_rest[] = {in_int("user-id", 5)};
    toulmin_spec *gen[4];
    size_t n_gen = key_specs(gen, gen_rest, 1);
    toulmin_spec *hash_rest[] = {in_int("user-id", 5), in_str("code", "x")};
    toulmin_spec *hash[4];
    size_t n_hash = key_specs(hash, hash_rest, 2);
    missing_inputs(tangostd_mfa_generate_backup_codes, gen, n_gen, "GenerateBackupCodes");
    missing_inputs(tangostd_mfa_hash_backup_code, hash, n_hash, "HashBackupCode");
    toulmin_spec *r3[] = {in_int("user-id", 5), in_int("code", 1)};
    n = key_specs(s, r3, N(r3));
    err = tangostd_mfa_hash_backup_code(ctx, s, n, NULL);
    ASSERT_NOT_NULL(err); /* code 형 오류 */
    toulmin_error_free(err);
    free_specs(s, n);
    gen[n_gen] = bad_out("codes");
    err = tangostd_mfa_generate_backup_codes(ctx, gen, n_gen + 1, NULL);
    ASSERT_NOT_NULL(err); /* 출력 오류 */
    toulmin_error_free(err);
    toulmin_spec_free(gen[n_gen]);
    setenv(TEST_KEY_ENV, "", 1);
    err = tangostd_mfa_generate_backup_codes(ctx, gen, n_gen, NULL);
    ASSERT_NOT_NULL(err);
    toulmin_error_free(err);
    err = tangostd_mfa_hash_backup_code(ctx, hash, n_hash, NULL);
    ASSERT_NOT_NULL(err);
    toulmin_error_free(err);
    free_specs(gen, n_gen);
    free_specs(hash, n_hash);
    toulmin_map_context_destroy(ctx);
}

/* TestBackupHash */
static void test_backup_hash(void) {
    const unsigned char key[] = "k";
    unsigned char sum[EVP_MAX_MD_SIZE];
    unsigned int len = 0;
    HMAC(EVP_sha256(), key, 1, (const unsigned char *)"42:abcd", 7, sum, &len);
    char *want = tangostd__hex_encode(sum, len);
    char *got = tangostd__mfa_backup_hash(key, 1, 42, "abcd");
    ASSERT_STR_EQ(got, want);
    char *o1 = tangostd__mfa_backup_hash(key, 1, 43, "abcd"), *o2 = tangostd__mfa_backup_hash(key, 1, 42, "abce");
    ASSERT_FALSE(tangostd_test_str_eq(o1, want) || tangostd_test_str_eq(o2, want));
    free(want);
    free(got);
    free(o1);
    free(o2);
}

static int64_t fixed_now(void) { return INT64_C(1800000000) * 1000000000; }

static const char *check_enc;
/* check(uid, code, last): failed, step, err */
static toulmin_error *check(toulmin_context *ctx, int64_t uid, const char *code, int64_t last, bool *failed,
                            int64_t *step) {
    toulmin_spec *rest[] = {in_int("user-id", uid), in_str("secret-enc", check_enc), in_str("code", code),
                            in_int("last-used-step", last), out("failed"), out("step")};
    toulmin_spec *s[8];
    size_t n = key_specs(s, rest, N(rest));
    ctx->set(ctx, "failed", toulmin_value_nil());
    ctx->set(ctx, "step", toulmin_value_nil());
    toulmin_error *err = tangostd_mfa_check_totp(ctx, s, n, NULL);
    free_specs(s, n);
    toulmin_value *f = ctx->get(ctx, "failed"), *st = ctx->get(ctx, "step");
    *failed = toulmin_value_kind_of(f) == TOULMIN_VALUE_BOOL && toulmin_value_as_bool(f);
    *step = toulmin_value_kind_of(st) == TOULMIN_VALUE_INT ? toulmin_value_as_int(st) : 0;
    return err;
}

/* TestCheckTotp */
static void test_check_totp(void) {
    setenv(TEST_KEY_ENV, TEST_KEY, 1);
    toulmin_context *ctx = new_ctx();
    const unsigned char raw[] = "12345678901234567890";
    char *enc = NULL;
    toulmin_error *err = tangostd__mfa_encrypt_secret(TEST_KEY_ENV, "nisabit", 42, raw, 20, &enc);
    ASSERT_NULL(err);
    if (err) {
        toulmin_error_free(err);
        toulmin_map_context_destroy(ctx);
        return;
    }
    check_enc = enc;
    int64_t (*saved)(void) = tangostd__now_hook;
    tangostd__now_hook = fixed_now;
    int64_t step = 1800000000 / 30;
    bool failed;
    int64_t got;
    for (int64_t off = -1; off <= 1; off++) {
        char c[7], typed[16];
        tangostd__mfa_totp_code(raw, 20, step + off, c);
        snprintf(typed, sizeof typed, " %.3s %s", c, c + 3);
        err = check(ctx, 42, typed, 0, &failed, &got);
        if (err || failed || got != step + off) fprintf(stderr, "  offset %lld\n", (long long)off);
        ASSERT_TRUE(!err && !failed && got == step + off);
        toulmin_error_free(err);
    }
    char c2[7], c0[7];
    tangostd__mfa_totp_code(raw, 20, step + 2, c2);
    tangostd__mfa_totp_code(raw, 20, step, c0);
    toulmin_error_free(check(ctx, 42, c2, 0, &failed, &got));
    ASSERT_TRUE(failed && got == 0); /* 창 밖 */
    toulmin_error_free(check(ctx, 42, c0, step, &failed, &got));
    ASSERT_TRUE(failed); /* 재사용 */
    const char *bad[] = {"12a456", "12345", "1234567"};
    for (size_t i = 0; i < N(bad); i++) {
        toulmin_error_free(check(ctx, 42, bad[i], 0, &failed, &got));
        ASSERT_TRUE(failed);
    }
    err = check(ctx, 43, c0, 0, &failed, &got);
    ASSERT_NOT_NULL(err); /* 다른 사용자 */
    toulmin_error_free(err);
    toulmin_spec *rest[] = {in_int("user-id", 42), in_str("secret-enc", enc), in_str("code", "000000"),
                            in_int("last-used-step", 0)};
    toulmin_spec *all[8];
    size_t n = key_specs(all, rest, N(rest));
    missing_inputs(tangostd_mfa_check_totp, all, n, "CheckTotp");
    all[n] = bad_out("failed");
    err = tangostd_mfa_check_totp(ctx, all, n + 1, NULL);
    ASSERT_NOT_NULL(err); /* 출력 오류 */
    toulmin_error_free(err);
    toulmin_spec_free(all[n]);
    free_specs(all, n);
    setenv(TEST_KEY_ENV, "abababababababababababababababababababababababababababababababab", 1);
    err = check(ctx, 42, c0, 0, &failed, &got);
    ASSERT_NOT_NULL(err); /* 다른 키 */
    toulmin_error_free(err);
    tangostd__now_hook = saved;
    free(enc);
    toulmin_map_context_destroy(ctx);
}

/* TestDecryptSecret */
static void test_decrypt_secret(void) {
    setenv(TEST_KEY_ENV, TEST_KEY, 1);
    char *enc = NULL;
    toulmin_error *err = tangostd__mfa_encrypt_secret(TEST_KEY_ENV, "nisabit", 7, (const unsigned char *)"raw", 3, &enc);
    ASSERT_NULL(err);
    toulmin_error_free(err);
    if (!enc) return;
    unsigned char *got = NULL;
    size_t n = 0;
    err = tangostd__mfa_decrypt_secret(TEST_KEY_ENV, "nisabit", 7, enc, &got, &n);
    ASSERT_TRUE(!err && n == 3 && memcmp(got, "raw", 3) == 0);
    toulmin_error_free(err);
    free(got);
    err = tangostd__mfa_decrypt_secret(TEST_KEY_ENV, "other", 7, enc, &got, &n);
    ASSERT_STR_EQ(err ? toulmin_error_message(err) : NULL, "cipher: message authentication failed");
    toulmin_error_free(err);
    char *short_b64 = tangostd__base64_encode("short", 5, TANGOSTD__B64_STD);
    char *short_enc = tangostd__sprintf("v1:%s", short_b64);
    const char *bad[] = {"v2:abc", "v1:!!!", short_enc};
    const char *msgs[] = {"mfa: unknown totp secret format", "illegal base64 data", "mfa: totp secret too short"};
    for (size_t i = 0; i < N(bad); i++) {
        err = tangostd__mfa_decrypt_secret(TEST_KEY_ENV, "nisabit", 7, bad[i], &got, &n);
        ASSERT_STR_EQ(err ? toulmin_error_message(err) : NULL, msgs[i]);
        toulmin_error_free(err);
    }
    free(short_b64);
    free(short_enc);
    setenv(TEST_KEY_ENV, "abcd", 1);
    err = tangostd__mfa_decrypt_secret(TEST_KEY_ENV, "nisabit", 7, enc, &got, &n);
    ASSERT_NOT_NULL(err);
    toulmin_error_free(err);
    char *enc2 = NULL;
    err = tangostd__mfa_encrypt_secret(TEST_KEY_ENV, "nisabit", 7, (const unsigned char *)"raw", 3, &enc2);
    ASSERT_STR_EQ(err ? toulmin_error_message(err) : NULL,
                  "mfa: " TEST_KEY_ENV " must be 64 hex characters (32 bytes)");
    ASSERT_NULL(enc2);
    toulmin_error_free(err);
    free(enc);
}

/* TestGenerateBackupCodesSkipsDuplicates: 난수원을 고정 스트림으로 바꾼다 */
static unsigned char dup_stream[14 + 70];
static size_t dup_pos;
static int stream_rand(unsigned char *buf, size_t n) {
    if (dup_pos + n > sizeof dup_stream) return 0;
    memcpy(buf, dup_stream + dup_pos, n);
    dup_pos += n;
    return 1;
}
static void test_generate_backup_codes_skips_duplicates(void) {
    setenv(TEST_KEY_ENV, TEST_KEY, 1);
    memset(dup_stream, 0, 14);
    for (int i = 1; i <= 10; i++) memset(dup_stream + 14 + (i - 1) * 7, i, 7);
    dup_pos = 0;
    int (*saved)(unsigned char *, size_t) = tangostd__mfa_rand_hook;
    tangostd__mfa_rand_hook = stream_rand;
    toulmin_context *ctx = new_ctx();
    toulmin_spec *rest[] = {in_int("user-id", 1), out("codes")};
    toulmin_spec *s[4];
    size_t n = key_specs(s, rest, N(rest));
    toulmin_error *err = tangostd_mfa_generate_backup_codes(ctx, s, n, NULL);
    ASSERT_NULL(err);
    toulmin_error_free(err);
    toulmin_value *codes = ctx->get(ctx, "codes");
    ASSERT_TRUE(toulmin_value_len(codes) == 10);
    const char *c0 = toulmin_value_as_string(toulmin_value_list_at(codes, 0), NULL);
    const char *c1 = toulmin_value_as_string(toulmin_value_list_at(codes, 1), NULL);
    ASSERT_STR_EQ(c0, "aaaaa-aaaaa");
    ASSERT_FALSE(tangostd_test_str_eq(c0, c1));
    tangostd__mfa_rand_hook = saved;
    free_specs(s, n);
    toulmin_map_context_destroy(ctx);
}

/* TestKeyInputs */
static void test_key_inputs(void) {
    toulmin_spec *only_dom[] = {in_str("domain", "nisabit")};
    toulmin_spec *only_env[] = {in_str("key-env", TEST_KEY_ENV)};
    toulmin_spec *both[2];
    key_specs(both, NULL, 0);
    struct {
        const char *name;
        toulmin_spec **s;
        size_t n;
        const char *key_env, *dom;
        bool want_err;
    } cases[] = {
        {"missing key-env", only_dom, 1, NULL, NULL, true},
        {"missing domain", only_env, 1, NULL, NULL, true},
        {"both", both, 2, TEST_KEY_ENV, "nisabit", false},
    };
    for (size_t i = 0; i < N(cases); i++) {
        toulmin_context *ctx = new_ctx();
        char *k = NULL, *d = NULL;
        toulmin_error *err = tangostd__mfa_key_inputs(ctx, cases[i].s, cases[i].n, &k, &d);
        bool ok = (err != NULL) == cases[i].want_err &&
                  (cases[i].key_env ? tangostd_test_str_eq(k, cases[i].key_env) : k == NULL) &&
                  (cases[i].dom ? tangostd_test_str_eq(d, cases[i].dom) : d == NULL);
        if (!ok) fprintf(stderr, "  case %s\n", cases[i].name);
        ASSERT_TRUE(ok);
        toulmin_error_free(err);
        free(k);
        free(d);
        toulmin_map_context_destroy(ctx);
    }
    free_specs(only_dom, 1);
    free_specs(only_env, 1);
    free_specs(both, 2);
}

/* TestMasterKey */
static void test_master_key(void) {
    struct {
        const char *name, *value, *want;
        bool want_err;
    } cases[] = {
        {"valid", " " TEST_KEY " ", TEST_KEY, false},
        {"unset", "", "", true},
        {"not hex", "zz", "", true},
        {"short", "0001", "", true},
    };
    for (size_t i = 0; i < N(cases); i++) {
        setenv(TEST_KEY_ENV, cases[i].value, 1);
        unsigned char k[32];
        toulmin_error *err = tangostd__mfa_master_key(TEST_KEY_ENV, k);
        char *hex = err ? NULL : tangostd__hex_encode(k, 32);
        bool ok = (err != NULL) == cases[i].want_err && tangostd_test_str_eq(hex ? hex : "", cases[i].want);
        if (!ok) fprintf(stderr, "  case %s\n", cases[i].name);
        ASSERT_TRUE(ok);
        toulmin_error_free(err);
        free(hex);
    }
    unsetenv(TEST_KEY_ENV);
    unsigned char k[32];
    toulmin_error *err = tangostd__mfa_master_key(TEST_KEY_ENV, k);
    ASSERT_STR_EQ(err ? toulmin_error_message(err) : NULL, "mfa: " TEST_KEY_ENV " must be 64 hex characters (32 bytes)");
    toulmin_error_free(err);
}

/* TestMatchStep */
static void test_match_step(void) {
    const unsigned char key[] = "12345678901234567890";
    char c100[7], c99[7], c101[7], c97[7];
    tangostd__mfa_totp_code(key, 20, 100, c100);
    tangostd__mfa_totp_code(key, 20, 99, c99);
    tangostd__mfa_totp_code(key, 20, 101, c101);
    tangostd__mfa_totp_code(key, 20, 97, c97);
    struct {
        const char *name, *code;
        int64_t cur, last_used, want;
    } cases[] = {
        {"current step", c100, 100, 0, 100}, {"previous step", c99, 100, 0, 99}, {"next step", c101, 100, 0, 101},
        {"replayed step", c99, 100, 99, -1}, {"outside window", c97, 100, 0, -1}, {"wrong code", "abcdef", 100, 0, -1},
    };
    for (size_t i = 0; i < N(cases); i++) {
        int64_t got = tangostd__mfa_match_step(key, 20, cases[i].code, cases[i].cur, cases[i].last_used);
        if (got != cases[i].want) fprintf(stderr, "  case %s: got %lld\n", cases[i].name, (long long)got);
        ASSERT_TRUE(got == cases[i].want);
    }
}

/* TestNewGCM: C에는 AEAD 객체가 없어 encryptSecret으로 두 갈래(키 없음 오류, nonce 12 + tag 16)를 본다 */
static void test_new_gcm(void) {
    setenv(TEST_KEY_ENV, "", 1);
    char *enc = NULL;
    toulmin_error *err = tangostd__mfa_encrypt_secret(TEST_KEY_ENV, "nisabit", 1, (const unsigned char *)"x", 1, &enc);
    ASSERT_TRUE(err != NULL && enc == NULL);
    toulmin_error_free(err);
    setenv(TEST_KEY_ENV, TEST_KEY, 1);
    err = tangostd__mfa_encrypt_secret(TEST_KEY_ENV, "nisabit", 1, (const unsigned char *)"x", 1, &enc);
    ASSERT_NULL(err);
    toulmin_error_free(err);
    size_t n = 0;
    unsigned char *data = enc ? tangostd__base64_decode(enc + 3, strlen(enc + 3), TANGOSTD__B64_STD, &n) : NULL;
    ASSERT_TRUE(data && n == 12 + 1 + 16);
    free(data);
    free(enc);
}

/* TestNewTotpSecret */
static void test_new_totp_secret(void) {
    setenv(TEST_KEY_ENV, TEST_KEY, 1);
    toulmin_context *ctx = new_ctx();
    toulmin_spec *args[] = {in_int("user-id", 42), in_str("account-name", "a@b.c"), in_str("issuer", "nisabit")};
    toulmin_spec *rest[] = {args[0], args[1], args[2], out("secret"), out("secret-enc"), out("otpauth-uri")};
    toulmin_spec *s[10];
    size_t n = key_specs(s, rest, N(rest));
    toulmin_error *err = tangostd_mfa_new_totp_secret(ctx, s, n, NULL);
    ASSERT_NULL(err);
    toulmin_error_free(err);
    const char *secret = ctx_str(ctx, "secret"), *enc = ctx_str(ctx, "secret-enc"), *uri = ctx_str(ctx, "otpauth-uri");
    ASSERT_TRUE(secret && enc && strncmp(enc, "v1:", 3) == 0 && !strstr(enc, secret));
    if (secret && uri) {
        char *want = tangostd__sprintf(
            "otpauth://totp/nisabit:a@b.c?algorithm=SHA1&digits=6&issuer=nisabit&period=30&secret=%s", secret);
        ASSERT_STR_EQ(uri, want);
        free(want);
        /* base32 20바이트 = 32자, 알파벳 안 */
        ASSERT_TRUE(strlen(secret) == 32 && strspn(secret, TANGOSTD__MFA_B32_STD) == 32);
    }
    toulmin_spec_free(s[0]);
    toulmin_spec_free(s[1]);
    for (size_t i = 5; i < n; i++) toulmin_spec_free(s[i]);
    toulmin_spec *all[6];
    size_t n_all = key_specs(all, args, N(args));
    missing_inputs(tangostd_mfa_new_totp_secret, all, n_all, "NewTotpSecret");
    toulmin_spec *zero_rest[] = {in_int("user-id", 0), args[1], args[2]};
    n = key_specs(s, zero_rest, N(zero_rest));
    err = tangostd_mfa_new_totp_secret(ctx, s, n, NULL);
    ASSERT_STR_EQ(err ? toulmin_error_message(err) : NULL, "mfa: user id required");
    toulmin_error_free(err);
    toulmin_spec_free(s[0]);
    toulmin_spec_free(s[1]);
    toulmin_spec_free(s[2]);
    const char *outs[] = {"secret", "secret-enc", "otpauth-uri"};
    for (size_t i = 0; i < N(outs); i++) {
        all[n_all] = bad_out(outs[i]);
        err = tangostd_mfa_new_totp_secret(ctx, all, n_all + 1, NULL);
        if (!err) fprintf(stderr, "  expected output error for %s\n", outs[i]);
        ASSERT_NOT_NULL(err);
        toulmin_error_free(err);
        toulmin_spec_free(all[n_all]);
    }
    setenv(TEST_KEY_ENV, "", 1);
    err = tangostd_mfa_new_totp_secret(ctx, all, n_all, NULL);
    ASSERT_NOT_NULL(err);
    toulmin_error_free(err);
    free_specs(all, n_all);
    toulmin_map_context_destroy(ctx);
}

/* url.PathEscape / QueryEscape 갈래(issuer·account에 특수 문자) */
static void test_new_totp_secret_escape(void) {
    setenv(TEST_KEY_ENV, TEST_KEY, 1);
    toulmin_context *ctx = new_ctx();
    toulmin_spec *rest[] = {in_int("user-id", 1), in_str("account-name", "a b/c?"), in_str("issuer", "My App&Co"),
                            out("secret"), out("otpauth-uri")};
    toulmin_spec *s[8];
    size_t n = key_specs(s, rest, N(rest));
    toulmin_error *err = tangostd_mfa_new_totp_secret(ctx, s, n, NULL);
    ASSERT_NULL(err);
    toulmin_error_free(err);
    const char *secret = ctx_str(ctx, "secret");
    if (secret) {
        char *want = tangostd__sprintf("otpauth://totp/My%%20App&Co:a%%20b%%2Fc%%3F?algorithm=SHA1&digits=6&issuer=My+"
                                       "App%%26Co&period=30&secret=%s",
                                       secret);
        ASSERT_STR_EQ(ctx_str(ctx, "otpauth-uri"), want);
        free(want);
    }
    free_specs(s, n);
    toulmin_map_context_destroy(ctx);
}

/* TestNormalizeBackupCode */
static void test_normalize_backup_code(void) {
    const char *in[] = {" ABCD-EFGH ", "ab cd\tef", ""};
    const char *want[] = {"abcdefgh", "abcdef", ""};
    for (size_t i = 0; i < N(in); i++) {
        char *got = tangostd__mfa_normalize_backup_code(in[i]);
        ASSERT_STR_EQ(got, want[i]);
        free(got);
    }
}

/* TestSecretAAD */
static void test_secret_aad(void) {
    char *got = tangostd__mfa_secret_aad("nisabit", 42);
    ASSERT_STR_EQ(got, "nisabit-totp-secret:42");
    free(got);
}

/* TestSubKey */
static void test_sub_key(void) {
    setenv(TEST_KEY_ENV, "bad", 1);
    unsigned char k[32];
    toulmin_error *err = tangostd__mfa_sub_key(TEST_KEY_ENV, "nisabit", "totp-secret v1", k);
    ASSERT_NOT_NULL(err);
    toulmin_error_free(err);
    setenv(TEST_KEY_ENV, TEST_KEY, 1);
    err = tangostd__mfa_sub_key(TEST_KEY_ENV, "nisabit", "totp-secret v1", k);
    ASSERT_NULL(err);
    toulmin_error_free(err);
    unsigned char master[32], want[EVP_MAX_MD_SIZE];
    for (int i = 0; i < 32; i++) master[i] = (unsigned char)i;
    unsigned int len = 0;
    const char *msg = "nisabit mfa totp-secret v1";
    HMAC(EVP_sha256(), master, 32, (const unsigned char *)msg, strlen(msg), want, &len);
    ASSERT_TRUE(len == 32 && memcmp(k, want, 32) == 0);
}

/* TestTotpCode */
static void test_totp_code(void) {
    const unsigned char key[] = "12345678901234567890";
    struct {
        int64_t ts;
        const char *want;
    } cases[] = {
        {59, "287082"},         {1111111109, "081804"}, {1111111111, "050471"},
        {1234567890, "005924"}, {2000000000, "279037"}, {INT64_C(20000000000), "353130"},
    };
    for (size_t i = 0; i < N(cases); i++) {
        char got[7];
        tangostd__mfa_totp_code(key, 20, cases[i].ts / 30, got);
        if (strcmp(got, cases[i].want) != 0) fprintf(stderr, "  t=%lld: got %s\n", (long long)cases[i].ts, got);
        ASSERT_STR_EQ(got, cases[i].want);
    }
}

void run_tests(void) {
    test_funcs();
    test_backup_codes();
    test_backup_hash();
    test_check_totp();
    test_decrypt_secret();
    test_generate_backup_codes_skips_duplicates();
    test_key_inputs();
    test_master_key();
    test_match_step();
    test_new_gcm();
    test_new_totp_secret();
    test_new_totp_secret_escape();
    test_normalize_backup_code();
    test_secret_aad();
    test_sub_key();
    test_totp_code();
    unsetenv(TEST_KEY_ENV);
}
