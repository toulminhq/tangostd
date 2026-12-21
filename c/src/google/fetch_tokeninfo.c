#define _POSIX_C_SOURCE 200809L
#include "google_internal.h"
#include "../internal/internal.h"

#include <tangstd/errors.h>

#include <arpa/inet.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

/* FetchTokeninfo와 그 도우미: Init·currentClient, isJWTShape, isBase64URLPart, baseURL,
   allowedTokeninfoURL(최소 URL 파서), getTokeninfo. */

static pthread_mutex_t client_mu = PTHREAD_MUTEX_INITIALIZER;
static tangstd_google_client http_client;
static bool has_client;

void tangstd_google_init(const tangstd_google_client *c) {
    pthread_mutex_lock(&client_mu);
    has_client = c != NULL;
    if (c) http_client = *c;
    else memset(&http_client, 0, sizeof http_client);
    pthread_mutex_unlock(&client_mu);
}

bool tangstd__google_current_client(tangstd_google_client *out) {
    pthread_mutex_lock(&client_mu);
    bool ok = has_client;
    *out = http_client;
    pthread_mutex_unlock(&client_mu);
    return ok;
}

bool tangstd__google_is_base64url_part(const char *part, size_t n) {
    if (n == 0) return false;
    for (size_t i = 0; i < n; i++) {
        char r = part[i];
        bool ok = (r >= 'A' && r <= 'Z') || (r >= 'a' && r <= 'z') || (r >= '0' && r <= '9') || r == '-' || r == '_';
        if (!ok) return false;
    }
    return true;
}

bool tangstd__google_is_jwt_shape(const char *token) {
    size_t n = strlen(token);
    if (n == 0 || n > TANGSTD__GOOGLE_MAX_TOKEN_LEN) return false;
    size_t dots = 0;
    for (size_t i = 0; i < n; i++) dots += token[i] == '.';
    if (dots != 2) return false;
    const char *start = token;
    for (const char *p = token;; p++) {
        if (*p == '.' || *p == '\0') {
            if (!tangstd__google_is_base64url_part(start, (size_t)(p - start))) return false;
            if (*p == '\0') return true;
            start = p + 1;
        }
    }
}

char *tangstd__google_base_url(const char *env_name) {
    if (!env_name || !*env_name) return strdup(TANGSTD__GOOGLE_DEFAULT_BASE_URL);
    char *base = tangstd__google_trim_space(getenv(env_name));
    if (!base) return NULL;
    size_t n = strlen(base);
    while (n > 0 && base[n - 1] == '/') base[--n] = '\0';
    if (n == 0) {
        free(base);
        return strdup(TANGSTD__GOOGLE_DEFAULT_BASE_URL);
    }
    return base;
}

static tangine_error *parse_error(const char *url, const char *msg) {
    return tangine_errorf("parse \"%s\": %s", url, msg);
}

/* net/url.Parse 중 이 패키지에 필요한 부분: scheme(소문자로), authority의 hostname.
   *scheme·*host는 호출자 free. scheme이 없으면 "". */
static tangine_error *parse_url(const char *url, char **scheme, char **host) {
    *scheme = *host = NULL;
    for (const char *p = url; *p; p++)
        if ((unsigned char)*p < 0x20 || *p == 0x7f) return parse_error(url, "net/url: invalid control character in URL");
    const char *rest = url;
    size_t sl = 0;
    if ((url[0] >= 'a' && url[0] <= 'z') || (url[0] >= 'A' && url[0] <= 'Z')) {
        size_t i = 1;
        while ((url[i] >= 'a' && url[i] <= 'z') || (url[i] >= 'A' && url[i] <= 'Z') || (url[i] >= '0' && url[i] <= '9') ||
               url[i] == '+' || url[i] == '-' || url[i] == '.')
            i++;
        if (url[i] == ':') {
            sl = i;
            rest = url + i + 1;
        }
    } else if (url[0] == ':') {
        return parse_error(url, "missing protocol scheme");
    }
    *scheme = strndup(url, sl);
    if (!*scheme) return tangine_errorf("out of memory");
    for (char *p = *scheme; *p; p++)
        if (*p >= 'A' && *p <= 'Z') *p = (char)(*p + 32);
    if (strncmp(rest, "//", 2) != 0) {
        *host = strdup("");
        return *host ? NULL : tangine_errorf("out of memory");
    }
    rest += 2;
    size_t an = strcspn(rest, "/?#");
    const char *auth = rest;
    for (size_t i = an; i > 0; i--)
        if (rest[i - 1] == '@') { auth = rest + i; break; }
    size_t hn = an - (size_t)(auth - rest);
    const char *h = auth, *port = NULL;
    size_t hl = hn;
    if (hn > 0 && auth[0] == '[') {
        const char *close = memchr(auth, ']', hn);
        if (!close) goto bad_bracket;
        h = auth + 1;
        hl = (size_t)(close - h);
        port = close + 1;
        if (port < auth + hn && *port != ':') {
            free(*scheme);
            *scheme = NULL;
            return parse_error(url, "invalid port after host");
        }
    } else {
        const char *colon = NULL;
        for (size_t i = 0; i < hn; i++)
            if (auth[i] == ':') colon = auth + i;
        if (colon) {
            hl = (size_t)(colon - auth);
            port = colon;
        }
    }
    if (port && port < auth + hn) {
        for (const char *p = port + 1; p < auth + hn; p++)
            if (*p < '0' || *p > '9') {
                free(*scheme);
                *scheme = NULL;
                return parse_error(url, "invalid port");
            }
    }
    *host = strndup(h, hl);
    return *host ? NULL : tangine_errorf("out of memory");
bad_bracket:
    free(*scheme);
    *scheme = NULL;
    return parse_error(url, "missing ']' in host");
}

/* netip.ParseAddr(host).IsLoopback() */
static bool is_loopback_ip(const char *host) {
    char buf[64];
    size_t n = strcspn(host, "%");
    if (n >= sizeof buf) return false;
    memcpy(buf, host, n);
    buf[n] = '\0';
    unsigned char a[16];
    if (!host[n] && inet_pton(AF_INET, buf, a) == 1) return a[0] == 127;
    if (strchr(buf, ':') && inet_pton(AF_INET6, buf, a) == 1) {
        static const unsigned char v4mapped[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff};
        if (memcmp(a, v4mapped, 12) == 0) return a[12] == 127;
        for (int i = 0; i < 15; i++)
            if (a[i]) return false;
        return a[15] == 1;
    }
    return false;
}

bool tangstd__google_allowed_tokeninfo_url(const char *url, tangine_error **parse_err) {
    if (parse_err) *parse_err = NULL;
    char *scheme = NULL, *host = NULL;
    tangine_error *e = parse_url(url, &scheme, &host);
    if (e) {
        if (parse_err) *parse_err = e;
        else tangine_error_free(e);
        return false;
    }
    bool ok = false;
    if (strcmp(scheme, "https") == 0) ok = true;
    else if (strcmp(scheme, "http") == 0) ok = strcmp(host, "localhost") == 0 || is_loopback_ip(host);
    free(scheme);
    free(host);
    return ok;
}

void tangstd__google_tokeninfo_clear(tangstd__google_tokeninfo *t) {
    if (!t) return;
    free(t->iss);
    free(t->aud);
    free(t->sub);
    free(t->email);
    free(t->email_verified);
    free(t->exp);
    free(t->name);
    memset(t, 0, sizeof *t);
}

static bool ascii_equal_fold(const char *a, const char *b) {
    for (; *a && *b; a++, b++) {
        char x = (*a >= 'A' && *a <= 'Z') ? (char)(*a + 32) : *a;
        char y = (*b >= 'A' && *b <= 'Z') ? (char)(*b + 32) : *b;
        if (x != y) return false;
    }
    return *a == *b;
}

/* json.Decoder.Decode(&tokeninfo) 대응: 객체의 문자열 필드(이름은 대소문자 무시), 모르는 키는 무시,
   null은 그대로, 문자열이 아닌 값은 오류. */
static tangine_error *decode_tokeninfo(const char *body, size_t n, tangstd__google_tokeninfo *out) {
    tangine_value *v = NULL;
    tangine_error *e = tangstd__json_decode(body, n, true, &v);
    if (e) return e;
    static const char *const keys[] = {"iss", "aud", "sub", "email", "email_verified", "exp", "name"};
    char **fields[] = {&out->iss, &out->aud, &out->sub, &out->email, &out->email_verified, &out->exp, &out->name};
    tangine_value_kind k = tangine_value_kind_of(v);
    if (k == TANGINE_VALUE_MAP) {
        for (size_t i = 0; i < tangine_value_len(v) && !e; i++) {
            const char *key = tangine_value_map_key_at(v, i);
            const tangine_value *fv = tangine_value_map_value_at(v, i);
            for (size_t f = 0; f < 7; f++) {
                if (!ascii_equal_fold(key, keys[f])) continue;
                if (tangine_value_kind_of(fv) == TANGINE_VALUE_NIL) break;
                const char *s = tangine_value_as_string(fv, NULL);
                if (!s) {
                    e = tangine_errorf("json: cannot unmarshal %s into Go struct field tokeninfo.%s of type string",
                                       tangine_value_type_name(fv), keys[f]);
                    break;
                }
                char *d = strdup(s);
                if (!d) { e = tangine_errorf("out of memory"); break; }
                free(*fields[f]);
                *fields[f] = d;
                break;
            }
        }
    } else if (k != TANGINE_VALUE_NIL) {
        e = tangine_errorf("json: cannot unmarshal %s into Go value of type google.tokeninfo", tangine_value_type_name(v));
    }
    tangine_value_release(v);
    return e;
}

tangine_error *tangstd__google_get_tokeninfo(const char *base, const char *token, tangstd__google_tokeninfo *out) {
    memset(out, 0, sizeof *out);
    char *url = tangstd__sprintf("%s/tokeninfo?id_token=%s", base, token);
    if (!url) return tangine_errorf("out of memory");
    tangine_error *e = NULL;
    if (!tangstd__google_allowed_tokeninfo_url(url, &e)) {
        free(url);
        if (e) return e;
        return tangine_errorf("google tokeninfo: base \"%s\" is neither https nor a loopback http address", base);
    }
    tangstd_google_client c;
    if (!tangstd__google_current_client(&c) || !c.get) {
        free(url);
        return tangine_errorf("google tokeninfo: no HTTP client (tangstd_google_init not called)");
    }
    int status = 0;
    char *body = NULL;
    size_t len = 0;
    e = c.get(c.self, url, TANGSTD__GOOGLE_REQUEST_TIMEOUT, &status, &body, &len);
    free(url);
    if (e) {
        free(body);
        return e;
    }
    if (status != 200) {
        free(body);
        return tangine_errorf("google tokeninfo: status %d", status);
    }
    if (len > TANGSTD__GOOGLE_MAX_BODY_LEN) len = TANGSTD__GOOGLE_MAX_BODY_LEN;
    tangstd__google_tokeninfo info = {0};
    e = decode_tokeninfo(body ? body : "", body ? len : 0, &info);
    free(body);
    if (e) {
        tangstd__google_tokeninfo_clear(&info);
        return tangine_error_wrap(e, "google tokeninfo: decode");
    }
    *out = info;
    return NULL;
}

static tangine_error *unauthorized(tangine_error *cause) { return &tangstd_errors_wrap(401, "", "", cause)->base; }

tangine_error *tangstd_google_fetch_tokeninfo(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                               void *user_data) {
    (void)user_data;
    char *token = NULL, *env_name = NULL;
    tangine_error *e = tangstd__arg_string(ctx, specs, n_specs, "id-token", &token);
    if (e) return e;
    e = tangstd__opt_string(ctx, specs, n_specs, "base-url-env", &env_name);
    if (e) {
        free(token);
        return e;
    }
    if (!tangstd__google_is_jwt_shape(token)) {
        free(token);
        free(env_name);
        return unauthorized(tangine_errorf("google id token: malformed"));
    }
    char *base = tangstd__google_base_url(env_name);
    free(env_name);
    tangstd__google_tokeninfo info;
    e = base ? tangstd__google_get_tokeninfo(base, token, &info) : tangine_errorf("out of memory");
    free(base);
    free(token);
    if (e) return unauthorized(e);
    tangine_value *m = tangine_value_map();
    const char *keys[] = {"iss", "aud", "sub", "email", "email-verified", "exp", "name"};
    const char *vals[] = {info.iss, info.aud, info.sub, info.email, info.email_verified, info.exp, info.name};
    bool ok = m != NULL;
    for (size_t i = 0; i < 7 && ok; i++) ok = tangine_value_map_set(m, keys[i], tangine_value_string(vals[i])) == TANGINE_OK;
    tangstd__google_tokeninfo_clear(&info);
    if (!ok) {
        tangine_value_release(m);
        return tangine_errorf("out of memory");
    }
    return tangine_specs_set(ctx, specs, n_specs, "tokeninfo", m);
}
