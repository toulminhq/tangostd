#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "auth_internal.h"

#include <crypt.h>
#include <openssl/crypto.h>

#include <stdlib.h>
#include <string.h>

/* bcrypt (golang.org/x/crypto/bcrypt 대응, 계산은 libxcrypt) */
#define BCRYPT_DEFAULT_COST 10
#define BCRYPT_MIN_COST 4
#define BCRYPT_MAX_COST 31
#define BCRYPT_MIN_HASH_SIZE 59

/* bcrypt(password, setting) → 새 문자열(호출자 free). 실패하면 NULL. */
static char *bcrypt_crypt(const char *password, const char *setting) {
    struct crypt_data *data = calloc(1, sizeof *data);
    if (!data) return NULL;
    char *r = crypt_rn(password, setting, data, (int)sizeof *data);
    char *out = (r && r[0] != '*') ? strdup(r) : NULL;
    explicit_bzero(data, sizeof *data);
    free(data);
    return out;
}

/* NUL 종료 사본(비밀번호 안의 NUL에서 끊긴다: crypt는 C 문자열을 받는다) */
static char *pw_copy(const char *pw, size_t n) {
    char *s = malloc(n + 1);
    if (!s) return NULL;
    memcpy(s, pw, n);
    s[n] = '\0';
    return s;
}

/* bcrypt.CompareHashAndPassword — 오류 메시지는 x/crypto/bcrypt와 같다 */
static toulmin_error *bcrypt_compare(const char *hash, const char *pw, size_t pw_n) {
    size_t hn = strlen(hash);
    if (hn < BCRYPT_MIN_HASH_SIZE)
        return toulmin_errorf("crypto/bcrypt: hashedSecret too short to be a bcrypted password");
    if (hash[0] != '$')
        return toulmin_errorf("crypto/bcrypt: bcrypt hashes must start with '$', but hashedSecret started with '%c'", hash[0]);
    if (hash[1] > '2')
        return toulmin_errorf("crypto/bcrypt: bcrypt algorithm version '%c' requested is newer than current version '2'", hash[1]);
    size_t n = hash[2] != '$' ? 4 : 3;
    /* decodeCost: strconv.Atoi(두 글자) */
    char cs[3] = {hash[n], hash[n + 1], '\0'};
    char *end = NULL;
    long cost = strtol(cs, &end, 10);
    if (end != cs + 2 || cs[0] == ' ' || cs[0] == '\t')
        return toulmin_errorf("strconv.Atoi: parsing \"%s\": invalid syntax", cs);
    if (cost < BCRYPT_MIN_COST || cost > BCRYPT_MAX_COST)
        return toulmin_errorf("crypto/bcrypt: cost %ld is outside allowed inclusive range %d..%d", cost, BCRYPT_MIN_COST, BCRYPT_MAX_COST);
    char *p = pw_copy(pw, pw_n);
    if (!p) return toulmin_errorf("out of memory");
    /* major가 '2'가 아니면 libxcrypt가 다른 알고리즘(MD5 등)으로 읽으므로 계산하지 않고 불일치로 본다. */
    char *got = hash[1] == '2' ? bcrypt_crypt(p, hash) : NULL;
    explicit_bzero(p, pw_n);
    free(p);
    bool ok = got && strlen(got) == hn && CRYPTO_memcmp(got, hash, hn) == 0;
    free(got);
    if (ok) return NULL;
    return toulmin_errorf("crypto/bcrypt: hashedPassword is not the hash of the given password");
}

static toulmin_error *arg_bytes(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, const char *name,
                                toulmin_value **v, const char **s, size_t *n) {
    toulmin_error *e = toulmin_arg(ctx, specs, n_specs, name, TOULMIN_VALUE_STRING, v);
    if (e) return e;
    *s = toulmin_value_as_string(*v, n);
    return NULL;
}

/* HashPassword — do: 평문 비밀번호를 bcrypt 해시로 바꿔 hashed-password로 낸다 */
toulmin_error *tangostd_auth_hash_password(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    toulmin_value *pv = NULL;
    const char *pw = NULL;
    size_t pn = 0;
    toulmin_error *e = arg_bytes(ctx, specs, n_specs, "password", &pv, &pw, &pn);
    if (e) return e;
    if (pn > 72) {
        toulmin_value_release(pv);
        return toulmin_errorf("bcrypt: password length exceeds 72 bytes");
    }
    char setting[CRYPT_GENSALT_OUTPUT_SIZE];
    char *p = pw_copy(pw, pn);
    toulmin_value_release(pv);
    if (!p) return toulmin_errorf("out of memory");
    char *hash = NULL;
    if (crypt_gensalt_rn("$2a$", BCRYPT_DEFAULT_COST, NULL, 0, setting, (int)sizeof setting))
        hash = bcrypt_crypt(p, setting);
    explicit_bzero(p, pn);
    free(p);
    if (!hash) return toulmin_errorf("crypto/bcrypt: hashing failed");
    e = toulmin_specs_set(ctx, specs, n_specs, "hashed-password", toulmin_value_string(hash));
    free(hash);
    return e;
}

/* VerifyPassword — rule: bcrypt 해시와 평문이 일치하면 +1, 아니면 -1. 해시가 비면 DummyHash로 시간을 맞추고 -1 */
toulmin_status tangostd_auth_verify_password(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                             void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    *out_verdict = -1;
    *out_evidence = NULL;
    toulmin_value *hv = NULL, *pv = NULL;
    toulmin_error *e = toulmin_opt_arg(ctx, specs, n_specs, "password-hash", TOULMIN_VALUE_STRING, &hv);
    if (e) { *out_evidence = toulmin_value_error(e); return TOULMIN_OK; }
    const char *pw = NULL;
    size_t pn = 0;
    e = arg_bytes(ctx, specs, n_specs, "password", &pv, &pw, &pn);
    if (e) {
        toulmin_value_release(hv);
        *out_evidence = toulmin_value_error(e);
        return TOULMIN_OK;
    }
    const char *hash = hv ? toulmin_value_as_string(hv, NULL) : "";
    if (!hash || hash[0] == '\0') {
        toulmin_error_free(bcrypt_compare(TANGOSTD_AUTH_DUMMY_HASH, pw, pn));
        e = toulmin_errorf("auth: no password hash");
        if (e) e->type = TANGOSTD_AUTH_ERR_NO_PASSWORD_HASH;
    } else {
        e = bcrypt_compare(hash, pw, pn);
    }
    toulmin_value_release(hv);
    toulmin_value_release(pv);
    if (e) { *out_evidence = toulmin_value_error(e); return TOULMIN_OK; }
    *out_verdict = 1;
    return TOULMIN_OK;
}
