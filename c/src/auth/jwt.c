#define _POSIX_C_SOURCE 200809L
#include "auth_internal.h"
#include "../internal/internal.h"

#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/rand.h>
#include <openssl/sha.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* --- 작은 도우미 --- */

void tangstd__auth_rand_bytes(unsigned char *p, size_t n) {
    /* Go 1.24+ crypto/rand.Read는 실패하면 프로세스를 멈춘다. 같은 꼴로 둔다. */
    if (RAND_bytes(p, (int)n) != 1) abort();
}

char *tangstd__auth_sha256_hex(const void *p, size_t n) {
    unsigned char sum[SHA256_DIGEST_LENGTH];
    SHA256(p, n, sum);
    return tangstd__hex_encode(sum, sizeof sum);
}

char *tangstd__auth_refresh_token_hash(const char *token) {
    return tangstd__auth_sha256_hex(token ? token : "", token ? strlen(token) : 0);
}

/* jwtSecret — Config.SecretEnv가 가리키는 환경 변수에서 서명 비밀을 읽는다 */
tangine_error *tangstd__auth_jwt_secret(const tangstd__auth_config *cfg, char **out) {
    *out = NULL;
    const char *name = cfg && cfg->secret_env ? cfg->secret_env : "";
    if (name[0] == '\0') return tangine_errorf("auth: SecretEnv not configured");
    const char *secret = getenv(name);
    if (!secret || secret[0] == '\0') return tangine_errorf("auth: %s not set", name);
    if (strlen(secret) < TANGSTD__AUTH_MIN_SECRET_LEN)
        return tangine_errorf("auth: %s must be at least %d bytes", name, TANGSTD__AUTH_MIN_SECRET_LEN);
    *out = strdup(secret);
    return *out ? NULL : tangine_errorf("out of memory");
}

/* json.Unmarshal의 UnmarshalTypeError에 쓰는 JSON 값 이름 */
static const char *json_kind_name(const tangine_value *v) {
    switch (tangine_value_kind_of(v)) {
    case TANGINE_VALUE_BOOL: return "bool";
    case TANGINE_VALUE_INT:
    case TANGINE_VALUE_FLOAT: return "number";
    case TANGINE_VALUE_STRING: return "string";
    case TANGINE_VALUE_LIST: return "array";
    default: return "object";
    }
}

/* claimsToMap — passthrough claims(any)를 JSON 왕복으로 맵으로 바꾼다 (nil → 빈 맵) */
tangine_error *tangstd__auth_claims_to_map(const tangine_value *in, tangine_value **out) {
    *out = NULL;
    if (tangine_value_is_nil(in)) {
        *out = tangine_value_map();
        return *out ? NULL : tangine_errorf("out of memory");
    }
    tangstd__buf b = {0};
    tangine_error *e = tangstd__json_encode(&b, in, NULL);
    if (e) { tangstd__buf_free(&b); return e; }
    if (b.failed) { tangstd__buf_free(&b); return tangine_errorf("out of memory"); }
    tangine_value *v = NULL;
    e = tangstd__json_decode(b.data ? b.data : "", b.len, true, &v);
    tangstd__buf_free(&b);
    if (e) return e;
    if (tangine_value_kind_of(v) == TANGINE_VALUE_NIL) {
        tangine_value_release(v);
        *out = tangine_value_map();
        return *out ? NULL : tangine_errorf("out of memory");
    }
    if (tangine_value_kind_of(v) != TANGINE_VALUE_MAP) {
        e = tangine_errorf("json: cannot unmarshal %s into Go value of type jwt.MapClaims", json_kind_name(v));
        tangine_value_release(v);
        return e;
    }
    *out = v;
    return NULL;
}

/* base64url(패딩 없음) 문자열을 b에 붙인다 */
static void put_seg(tangstd__buf *b, const void *p, size_t n) {
    char *s = tangstd__base64_encode(p, n, TANGSTD__B64_RAW_URL);
    if (!s) { b->failed = true; return; }
    tangstd__buf_puts(b, s);
    free(s);
}

/* signToken — claims에 exp(now+ttl)·무작위 jti(리프레시면 typ=refresh)를 넣어 HS256 JWT로 서명한다 */
tangine_error *tangstd__auth_sign_token(const tangstd__auth_config *cfg, int64_t ttl, const char *ttl_name,
                                         const tangine_value *claims, char **out_token, int64_t *out_exp_ns) {
    *out_token = NULL;
    *out_exp_ns = 0;
    char *secret = NULL;
    tangine_error *e = tangstd__auth_jwt_secret(cfg, &secret);
    if (e) return e;
    if (ttl <= 0) { free(secret); return tangine_errorf("auth: %s not configured", ttl_name); }
    tangine_value *m = NULL;
    e = tangstd__auth_claims_to_map(claims, &m);
    if (e) { free(secret); return tangine_error_wrap(e, "auth: marshal claims"); }

    int64_t exp = tangstd__now() + ttl;
    int64_t exp_unix = exp / 1000000000;
    if (exp % 1000000000 < 0) exp_unix--;
    unsigned char jb[16];
    tangstd__auth_rand_bytes(jb, sizeof jb);
    char *jti = tangstd__hex_encode(jb, sizeof jb);
    bool ok = jti != NULL;
    ok = ok && tangine_value_map_set(m, "exp", tangine_value_int(exp_unix)) == TANGINE_OK;
    ok = ok && tangine_value_map_set(m, "jti", tangine_value_string(jti)) == TANGINE_OK;
    if (ok && strcmp(ttl_name, "RefreshTTL") == 0)
        ok = tangine_value_map_set(m, "typ", tangine_value_string(TANGSTD__AUTH_REFRESH_TYP)) == TANGINE_OK;
    free(jti);

    tangstd__buf payload = {0};
    if (ok) e = tangstd__json_encode(&payload, m, NULL);
    tangine_value_release(m);
    if (e || !ok || payload.failed) {
        tangstd__buf_free(&payload);
        free(secret);
        return e ? e : tangine_errorf("out of memory");
    }

    static const char header[] = "{\"alg\":\"HS256\",\"typ\":\"JWT\"}";
    tangstd__buf tok = {0};
    put_seg(&tok, header, sizeof header - 1);
    tangstd__buf_putc(&tok, '.');
    put_seg(&tok, payload.data, payload.len);
    tangstd__buf_free(&payload);
    unsigned char mac[EVP_MAX_MD_SIZE];
    unsigned int mac_len = 0;
    if (!tok.failed &&
        !HMAC(EVP_sha256(), secret, (int)strlen(secret), (const unsigned char *)tok.data, tok.len, mac, &mac_len))
        tok.failed = true;
    free(secret);
    tangstd__buf_putc(&tok, '.');
    put_seg(&tok, mac, mac_len);
    char *s = tangstd__buf_take(&tok);
    if (!s) return tangine_errorf("out of memory");
    *out_token = s;
    *out_exp_ns = exp;
    return NULL;
}

/* --- parseToken (golang-jwt/v5 ParseWithClaims + WithValidMethods{"HS256"} + WithJSONNumber
       + WithExpirationRequired 와 같은 검사 순서·오류 메시지) --- */

/* Parser.DecodeSegment(base64.RawURLEncoding). 실패하면 Go 꼴 오류. */
static tangine_error *decode_seg(const char *s, size_t n, unsigned char **out, size_t *out_n) {
    *out = NULL;
    for (size_t i = 0; i < n; i++)
        if (s[i] == '\r' || s[i] == '\n') return tangine_errorf("segment contains line breaks");
    static const char url[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    for (size_t i = 0; i < n; i++)
        if (s[i] == '\0' || !strchr(url, s[i])) return tangine_errorf("illegal base64 data at input byte %zu", i);
    if (n % 4 == 1) return tangine_errorf("illegal base64 data at input byte %zu", n - 1);
    *out = tangstd__base64_decode(s, n, TANGSTD__B64_RAW_URL, out_n);
    return *out ? NULL : tangine_errorf("out of memory");
}

static tangine_error *malformed(const char *what, tangine_error *cause) {
    return tangine_error_wrap(cause, "token is malformed: %s", what);
}

/* jwt.GetSigningMethod에 등록된 alg */
static bool alg_registered(const char *alg) {
    static const char *const algs[] = {"HS256", "HS384", "HS512", "RS256", "RS384", "RS512", "PS256",
                                       "PS384", "PS512", "ES256", "ES384", "ES512", "EdDSA", "none"};
    for (size_t i = 0; i < sizeof algs / sizeof algs[0]; i++)
        if (strcmp(alg, algs[i]) == 0) return true;
    return false;
}

/* time.Duration(sec * 1s).String() (정수 초) */
static void fmt_seconds(tangstd__buf *b, int64_t s) {
    if (s < 0) { tangstd__buf_putc(b, '-'); s = -s; }
    int64_t h = s / 3600, m = s / 60 % 60, x = s % 60;
    if (h) tangstd__buf_printf(b, "%lldh%lldm%llds", (long long)h, (long long)m, (long long)x);
    else if (m) tangstd__buf_printf(b, "%lldm%llds", (long long)m, (long long)x);
    else tangstd__buf_printf(b, "%llds", (long long)x);
}

/* MapClaims.parseNumericDate: 없으면 false. 수가 아니면 *err. 있으면 초 단위로 내린 유닉스 나노초. */
static bool numeric_date(const tangine_value *claims, const char *key, int64_t *out_ns, bool *bad) {
    tangine_value *v = NULL;
    *bad = false;
    if (!tangine_value_map_get(claims, key, &v)) return false;
    double f;
    switch (tangine_value_kind_of(v)) {
    case TANGINE_VALUE_INT: f = (double)tangine_value_as_int(v); break;
    case TANGINE_VALUE_FLOAT: f = tangine_value_as_float(v); break;
    default: *bad = true; return true;
    }
    /* newNumericDateFromSeconds: time.Unix(int64(round), int64(frac*1e9)).Truncate(time.Second) */
    if (!(f < 9.2e9 && f > -9.2e9)) f = f > 0 ? 9.2e9 : -9.2e9;
    double ip, frac = modf(f, &ip);
    int64_t ns = (int64_t)ip * 1000000000 + (int64_t)(frac * 1e9);
    int64_t sec = ns / 1000000000;
    if (ns % 1000000000 < 0) sec--;
    *out_ns = sec * 1000000000;
    return true;
}

/* Validator.Validate(exp 필수, nbf). 오류들을 ", "로 잇는다. */
static tangine_error *validate_claims(const tangine_value *claims) {
    int64_t now = tangstd__now();
    tangstd__buf b = {0};
    int64_t t;
    bool bad;
    if (!numeric_date(claims, "exp", &t, &bad)) {
        tangstd__buf_puts(&b, "token is missing required claim: exp claim is required");
    } else if (bad) {
        tangstd__buf_puts(&b, "invalid type for claim: exp is invalid");
    } else if (!(now < t)) {
        tangstd__buf_puts(&b, "token is expired by ");
        fmt_seconds(&b, (now - t) / 1000000000);
    }
    if (numeric_date(claims, "nbf", &t, &bad)) {
        if (bad || now < t) {
            if (b.len) tangstd__buf_puts(&b, ", ");
            tangstd__buf_puts(&b, bad ? "invalid type for claim: nbf is invalid" : "token is not valid yet");
        }
    }
    if (b.failed) { tangstd__buf_free(&b); return tangine_errorf("out of memory"); }
    if (b.len == 0) { tangstd__buf_free(&b); return NULL; }
    tangine_error *e = tangine_errorf("token has invalid claims: %s", b.data);
    tangstd__buf_free(&b);
    return e;
}

tangine_error *tangstd__auth_parse_token(const char *token, tangine_value **out) {
    *out = NULL;
    tangstd__auth_config cfg;
    tangstd__auth_current_config(&cfg);
    char *secret = NULL;
    tangine_error *e = tangstd__auth_jwt_secret(&cfg, &secret);
    tangstd__auth_config_free(&cfg);
    if (e) return e;

    /* splitToken: 정확히 점 두 개 */
    const char *d1 = strchr(token, '.');
    const char *d2 = d1 ? strchr(d1 + 1, '.') : NULL;
    if (!d1 || !d2 || strchr(d2 + 1, '.')) {
        free(secret);
        return tangine_errorf("token is malformed: token contains an invalid number of segments");
    }
    unsigned char *hb = NULL, *cb = NULL, *sig = NULL;
    size_t hn = 0, cn = 0, sn = 0;
    tangine_value *header = NULL, *claims = NULL;

    if ((e = decode_seg(token, (size_t)(d1 - token), &hb, &hn))) { e = malformed("could not base64 decode header", e); goto done; }
    if ((e = tangstd__json_decode((const char *)hb, hn, false, &header))) { e = malformed("could not JSON decode header", e); goto done; }
    if (tangine_value_kind_of(header) != TANGINE_VALUE_MAP && tangine_value_kind_of(header) != TANGINE_VALUE_NIL) {
        e = malformed("could not JSON decode header",
                      tangine_errorf("json: cannot unmarshal %s into Go value of type map[string]interface {}",
                                     json_kind_name(header)));
        goto done;
    }
    if ((e = decode_seg(d1 + 1, (size_t)(d2 - d1 - 1), &cb, &cn))) { e = malformed("could not base64 decode claim", e); goto done; }
    if ((e = tangstd__json_decode((const char *)cb, cn, true, &claims))) { e = malformed("could not JSON decode claim", e); goto done; }
    if (tangine_value_kind_of(claims) == TANGINE_VALUE_NIL) {
        tangine_value_release(claims);
        claims = tangine_value_map();
        if (!claims) { e = tangine_errorf("out of memory"); goto done; }
    } else if (tangine_value_kind_of(claims) != TANGINE_VALUE_MAP) {
        e = malformed("could not JSON decode claim",
                      tangine_errorf("json: cannot unmarshal %s into Go value of type jwt.MapClaims", json_kind_name(claims)));
        goto done;
    }
    tangine_value *algv = NULL;
    const char *alg = NULL;
    if (tangine_value_map_get(header, "alg", &algv)) alg = tangine_value_as_string(algv, NULL);
    if (!alg) { e = tangine_errorf("token is unverifiable: signing method (alg) is unspecified"); goto done; }
    if (!alg_registered(alg)) { e = tangine_errorf("token is unverifiable: signing method (alg) is unavailable"); goto done; }
    if ((e = decode_seg(d2 + 1, strlen(d2 + 1), &sig, &sn))) { e = malformed("could not base64 decode signature", e); goto done; }
    if (strcmp(alg, "HS256") != 0) {
        e = tangine_errorf("token signature is invalid: signing method %s is invalid", alg);
        goto done;
    }
    unsigned char mac[EVP_MAX_MD_SIZE];
    unsigned int mac_len = 0;
    if (!HMAC(EVP_sha256(), secret, (int)strlen(secret), (const unsigned char *)token, (size_t)(d2 - token), mac, &mac_len)) {
        e = tangine_errorf("out of memory");
        goto done;
    }
    if (sn != mac_len || CRYPTO_memcmp(sig, mac, mac_len) != 0) {
        e = tangine_errorf("token signature is invalid: signature is invalid");
        goto done;
    }
    if ((e = validate_claims(claims))) goto done;
    *out = claims;
    claims = NULL;
done:
    free(secret);
    free(hb);
    free(cb);
    free(sig);
    tangine_value_release(header);
    tangine_value_release(claims);
    return e;
}
