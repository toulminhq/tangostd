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

void tangostd__auth_rand_bytes(unsigned char *p, size_t n) {
    /* Go 1.24+ crypto/rand.Read는 실패하면 프로세스를 멈춘다. 같은 꼴로 둔다. */
    if (RAND_bytes(p, (int)n) != 1) abort();
}

char *tangostd__auth_sha256_hex(const void *p, size_t n) {
    unsigned char sum[SHA256_DIGEST_LENGTH];
    SHA256(p, n, sum);
    return tangostd__hex_encode(sum, sizeof sum);
}

char *tangostd__auth_refresh_token_hash(const char *token) {
    return tangostd__auth_sha256_hex(token ? token : "", token ? strlen(token) : 0);
}

/* jwtSecret — Config.SecretEnv가 가리키는 환경 변수에서 서명 비밀을 읽는다 */
toulmin_error *tangostd__auth_jwt_secret(const tangostd__auth_config *cfg, char **out) {
    *out = NULL;
    const char *name = cfg && cfg->secret_env ? cfg->secret_env : "";
    if (name[0] == '\0') return toulmin_errorf("auth: SecretEnv not configured");
    const char *secret = getenv(name);
    if (!secret || secret[0] == '\0') return toulmin_errorf("auth: %s not set", name);
    if (strlen(secret) < TANGOSTD__AUTH_MIN_SECRET_LEN)
        return toulmin_errorf("auth: %s must be at least %d bytes", name, TANGOSTD__AUTH_MIN_SECRET_LEN);
    *out = strdup(secret);
    return *out ? NULL : toulmin_errorf("out of memory");
}

/* json.Unmarshal의 UnmarshalTypeError에 쓰는 JSON 값 이름 */
static const char *json_kind_name(const toulmin_value *v) {
    switch (toulmin_value_kind_of(v)) {
    case TOULMIN_VALUE_BOOL: return "bool";
    case TOULMIN_VALUE_INT:
    case TOULMIN_VALUE_FLOAT: return "number";
    case TOULMIN_VALUE_STRING: return "string";
    case TOULMIN_VALUE_LIST: return "array";
    default: return "object";
    }
}

/* claimsToMap — passthrough claims(any)를 JSON 왕복으로 맵으로 바꾼다 (nil → 빈 맵) */
toulmin_error *tangostd__auth_claims_to_map(const toulmin_value *in, toulmin_value **out) {
    *out = NULL;
    if (toulmin_value_is_nil(in)) {
        *out = toulmin_value_map();
        return *out ? NULL : toulmin_errorf("out of memory");
    }
    tangostd__buf b = {0};
    toulmin_error *e = tangostd__json_encode(&b, in, NULL);
    if (e) { tangostd__buf_free(&b); return e; }
    if (b.failed) { tangostd__buf_free(&b); return toulmin_errorf("out of memory"); }
    toulmin_value *v = NULL;
    e = tangostd__json_decode(b.data ? b.data : "", b.len, true, &v);
    tangostd__buf_free(&b);
    if (e) return e;
    if (toulmin_value_kind_of(v) == TOULMIN_VALUE_NIL) {
        toulmin_value_release(v);
        *out = toulmin_value_map();
        return *out ? NULL : toulmin_errorf("out of memory");
    }
    if (toulmin_value_kind_of(v) != TOULMIN_VALUE_MAP) {
        e = toulmin_errorf("json: cannot unmarshal %s into Go value of type jwt.MapClaims", json_kind_name(v));
        toulmin_value_release(v);
        return e;
    }
    *out = v;
    return NULL;
}

/* base64url(패딩 없음) 문자열을 b에 붙인다 */
static void put_seg(tangostd__buf *b, const void *p, size_t n) {
    char *s = tangostd__base64_encode(p, n, TANGOSTD__B64_RAW_URL);
    if (!s) { b->failed = true; return; }
    tangostd__buf_puts(b, s);
    free(s);
}

/* signToken — claims에 exp(now+ttl)·무작위 jti(리프레시면 typ=refresh)를 넣어 HS256 JWT로 서명한다 */
toulmin_error *tangostd__auth_sign_token(const tangostd__auth_config *cfg, int64_t ttl, const char *ttl_name,
                                         const toulmin_value *claims, char **out_token, int64_t *out_exp_ns) {
    *out_token = NULL;
    *out_exp_ns = 0;
    char *secret = NULL;
    toulmin_error *e = tangostd__auth_jwt_secret(cfg, &secret);
    if (e) return e;
    if (ttl <= 0) { free(secret); return toulmin_errorf("auth: %s not configured", ttl_name); }
    toulmin_value *m = NULL;
    e = tangostd__auth_claims_to_map(claims, &m);
    if (e) { free(secret); return toulmin_error_wrap(e, "auth: marshal claims"); }

    int64_t exp = tangostd__now() + ttl;
    int64_t exp_unix = exp / 1000000000;
    if (exp % 1000000000 < 0) exp_unix--;
    unsigned char jb[16];
    tangostd__auth_rand_bytes(jb, sizeof jb);
    char *jti = tangostd__hex_encode(jb, sizeof jb);
    bool ok = jti != NULL;
    ok = ok && toulmin_value_map_set(m, "exp", toulmin_value_int(exp_unix)) == TOULMIN_OK;
    ok = ok && toulmin_value_map_set(m, "jti", toulmin_value_string(jti)) == TOULMIN_OK;
    if (ok && strcmp(ttl_name, "RefreshTTL") == 0)
        ok = toulmin_value_map_set(m, "typ", toulmin_value_string(TANGOSTD__AUTH_REFRESH_TYP)) == TOULMIN_OK;
    free(jti);

    tangostd__buf payload = {0};
    if (ok) e = tangostd__json_encode(&payload, m, NULL);
    toulmin_value_release(m);
    if (e || !ok || payload.failed) {
        tangostd__buf_free(&payload);
        free(secret);
        return e ? e : toulmin_errorf("out of memory");
    }

    static const char header[] = "{\"alg\":\"HS256\",\"typ\":\"JWT\"}";
    tangostd__buf tok = {0};
    put_seg(&tok, header, sizeof header - 1);
    tangostd__buf_putc(&tok, '.');
    put_seg(&tok, payload.data, payload.len);
    tangostd__buf_free(&payload);
    unsigned char mac[EVP_MAX_MD_SIZE];
    unsigned int mac_len = 0;
    if (!tok.failed &&
        !HMAC(EVP_sha256(), secret, (int)strlen(secret), (const unsigned char *)tok.data, tok.len, mac, &mac_len))
        tok.failed = true;
    free(secret);
    tangostd__buf_putc(&tok, '.');
    put_seg(&tok, mac, mac_len);
    char *s = tangostd__buf_take(&tok);
    if (!s) return toulmin_errorf("out of memory");
    *out_token = s;
    *out_exp_ns = exp;
    return NULL;
}

/* --- parseToken (golang-jwt/v5 ParseWithClaims + WithValidMethods{"HS256"} + WithJSONNumber
       + WithExpirationRequired 와 같은 검사 순서·오류 메시지) --- */

/* Parser.DecodeSegment(base64.RawURLEncoding). 실패하면 Go 꼴 오류. */
static toulmin_error *decode_seg(const char *s, size_t n, unsigned char **out, size_t *out_n) {
    *out = NULL;
    for (size_t i = 0; i < n; i++)
        if (s[i] == '\r' || s[i] == '\n') return toulmin_errorf("segment contains line breaks");
    static const char url[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    for (size_t i = 0; i < n; i++)
        if (s[i] == '\0' || !strchr(url, s[i])) return toulmin_errorf("illegal base64 data at input byte %zu", i);
    if (n % 4 == 1) return toulmin_errorf("illegal base64 data at input byte %zu", n - 1);
    *out = tangostd__base64_decode(s, n, TANGOSTD__B64_RAW_URL, out_n);
    return *out ? NULL : toulmin_errorf("out of memory");
}

static toulmin_error *malformed(const char *what, toulmin_error *cause) {
    return toulmin_error_wrap(cause, "token is malformed: %s", what);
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
static void fmt_seconds(tangostd__buf *b, int64_t s) {
    if (s < 0) { tangostd__buf_putc(b, '-'); s = -s; }
    int64_t h = s / 3600, m = s / 60 % 60, x = s % 60;
    if (h) tangostd__buf_printf(b, "%lldh%lldm%llds", (long long)h, (long long)m, (long long)x);
    else if (m) tangostd__buf_printf(b, "%lldm%llds", (long long)m, (long long)x);
    else tangostd__buf_printf(b, "%llds", (long long)x);
}

/* MapClaims.parseNumericDate: 없으면 false. 수가 아니면 *err. 있으면 초 단위로 내린 유닉스 나노초. */
static bool numeric_date(const toulmin_value *claims, const char *key, int64_t *out_ns, bool *bad) {
    toulmin_value *v = NULL;
    *bad = false;
    if (!toulmin_value_map_get(claims, key, &v)) return false;
    double f;
    switch (toulmin_value_kind_of(v)) {
    case TOULMIN_VALUE_INT: f = (double)toulmin_value_as_int(v); break;
    case TOULMIN_VALUE_FLOAT: f = toulmin_value_as_float(v); break;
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
static toulmin_error *validate_claims(const toulmin_value *claims) {
    int64_t now = tangostd__now();
    tangostd__buf b = {0};
    int64_t t;
    bool bad;
    if (!numeric_date(claims, "exp", &t, &bad)) {
        tangostd__buf_puts(&b, "token is missing required claim: exp claim is required");
    } else if (bad) {
        tangostd__buf_puts(&b, "invalid type for claim: exp is invalid");
    } else if (!(now < t)) {
        tangostd__buf_puts(&b, "token is expired by ");
        fmt_seconds(&b, (now - t) / 1000000000);
    }
    if (numeric_date(claims, "nbf", &t, &bad)) {
        if (bad || now < t) {
            if (b.len) tangostd__buf_puts(&b, ", ");
            tangostd__buf_puts(&b, bad ? "invalid type for claim: nbf is invalid" : "token is not valid yet");
        }
    }
    if (b.failed) { tangostd__buf_free(&b); return toulmin_errorf("out of memory"); }
    if (b.len == 0) { tangostd__buf_free(&b); return NULL; }
    toulmin_error *e = toulmin_errorf("token has invalid claims: %s", b.data);
    tangostd__buf_free(&b);
    return e;
}

toulmin_error *tangostd__auth_parse_token(const char *token, toulmin_value **out) {
    *out = NULL;
    tangostd__auth_config cfg;
    tangostd__auth_current_config(&cfg);
    char *secret = NULL;
    toulmin_error *e = tangostd__auth_jwt_secret(&cfg, &secret);
    tangostd__auth_config_free(&cfg);
    if (e) return e;

    /* splitToken: 정확히 점 두 개 */
    const char *d1 = strchr(token, '.');
    const char *d2 = d1 ? strchr(d1 + 1, '.') : NULL;
    if (!d1 || !d2 || strchr(d2 + 1, '.')) {
        free(secret);
        return toulmin_errorf("token is malformed: token contains an invalid number of segments");
    }
    unsigned char *hb = NULL, *cb = NULL, *sig = NULL;
    size_t hn = 0, cn = 0, sn = 0;
    toulmin_value *header = NULL, *claims = NULL;

    if ((e = decode_seg(token, (size_t)(d1 - token), &hb, &hn))) { e = malformed("could not base64 decode header", e); goto done; }
    if ((e = tangostd__json_decode((const char *)hb, hn, false, &header))) { e = malformed("could not JSON decode header", e); goto done; }
    if (toulmin_value_kind_of(header) != TOULMIN_VALUE_MAP && toulmin_value_kind_of(header) != TOULMIN_VALUE_NIL) {
        e = malformed("could not JSON decode header",
                      toulmin_errorf("json: cannot unmarshal %s into Go value of type map[string]interface {}",
                                     json_kind_name(header)));
        goto done;
    }
    if ((e = decode_seg(d1 + 1, (size_t)(d2 - d1 - 1), &cb, &cn))) { e = malformed("could not base64 decode claim", e); goto done; }
    if ((e = tangostd__json_decode((const char *)cb, cn, true, &claims))) { e = malformed("could not JSON decode claim", e); goto done; }
    if (toulmin_value_kind_of(claims) == TOULMIN_VALUE_NIL) {
        toulmin_value_release(claims);
        claims = toulmin_value_map();
        if (!claims) { e = toulmin_errorf("out of memory"); goto done; }
    } else if (toulmin_value_kind_of(claims) != TOULMIN_VALUE_MAP) {
        e = malformed("could not JSON decode claim",
                      toulmin_errorf("json: cannot unmarshal %s into Go value of type jwt.MapClaims", json_kind_name(claims)));
        goto done;
    }
    toulmin_value *algv = NULL;
    const char *alg = NULL;
    if (toulmin_value_map_get(header, "alg", &algv)) alg = toulmin_value_as_string(algv, NULL);
    if (!alg) { e = toulmin_errorf("token is unverifiable: signing method (alg) is unspecified"); goto done; }
    if (!alg_registered(alg)) { e = toulmin_errorf("token is unverifiable: signing method (alg) is unavailable"); goto done; }
    if ((e = decode_seg(d2 + 1, strlen(d2 + 1), &sig, &sn))) { e = malformed("could not base64 decode signature", e); goto done; }
    if (strcmp(alg, "HS256") != 0) {
        e = toulmin_errorf("token signature is invalid: signing method %s is invalid", alg);
        goto done;
    }
    unsigned char mac[EVP_MAX_MD_SIZE];
    unsigned int mac_len = 0;
    if (!HMAC(EVP_sha256(), secret, (int)strlen(secret), (const unsigned char *)token, (size_t)(d2 - token), mac, &mac_len)) {
        e = toulmin_errorf("out of memory");
        goto done;
    }
    if (sn != mac_len || CRYPTO_memcmp(sig, mac, mac_len) != 0) {
        e = toulmin_errorf("token signature is invalid: signature is invalid");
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
    toulmin_value_release(header);
    toulmin_value_release(claims);
    return e;
}
