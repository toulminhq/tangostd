#define _POSIX_C_SOURCE 200809L
#include "google_internal.h"
#include "../internal/internal.h"

#include <tangostd/errors.h>

#include <arpa/inet.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

/* FetchTokeninfo와 그 도우미: Init·currentClient, isJWTShape, isBase64URLPart, baseURL,
   allowedTokeninfoURL(최소 URL 파서), getTokeninfo. */

static pthread_mutex_t client_mu = PTHREAD_MUTEX_INITIALIZER;
static tangostd_google_client http_client;
static bool has_client;

void tangostd_google_init(const tangostd_google_client *c) {
    pthread_mutex_lock(&client_mu);
    has_client = c != NULL;
    if (c) http_client = *c;
    else memset(&http_client, 0, sizeof http_client);
    pthread_mutex_unlock(&client_mu);
}

bool tangostd__google_current_client(tangostd_google_client *out) {
    pthread_mutex_lock(&client_mu);
    bool ok = has_client;
    *out = http_client;
    pthread_mutex_unlock(&client_mu);
    return ok;
}

bool tangostd__google_is_base64url_part(const char *part, size_t n) {
    if (n == 0) return false;
    for (size_t i = 0; i < n; i++) {
        char r = part[i];
        bool ok = (r >= 'A' && r <= 'Z') || (r >= 'a' && r <= 'z') || (r >= '0' && r <= '9') || r == '-' || r == '_';
        if (!ok) return false;
    }
    return true;
}

bool tangostd__google_is_jwt_shape(const char *token) {
    size_t n = strlen(token);
    if (n == 0 || n > TANGOSTD__GOOGLE_MAX_TOKEN_LEN) return false;
    size_t dots = 0;
    for (size_t i = 0; i < n; i++) dots += token[i] == '.';
    if (dots != 2) return false;
    const char *start = token;
    for (const char *p = token;; p++) {
        if (*p == '.' || *p == '\0') {
            if (!tangostd__google_is_base64url_part(start, (size_t)(p - start))) return false;
            if (*p == '\0') return true;
            start = p + 1;
        }
    }
}

char *tangostd__google_base_url(const char *env_name) {
    if (!env_name || !*env_name) return strdup(TANGOSTD__GOOGLE_DEFAULT_BASE_URL);
    char *base = tangostd__google_trim_space(getenv(env_name));
    if (!base) return NULL;
    size_t n = strlen(base);
    while (n > 0 && base[n - 1] == '/') base[--n] = '\0';
    if (n == 0) {
        free(base);
        return strdup(TANGOSTD__GOOGLE_DEFAULT_BASE_URL);
    }
    return base;
}

static toulmin_error *parse_error(const char *url, const char *msg) {
    return toulmin_errorf("parse \"%s\": %s", url, msg);
}

/* net/url.Parse 중 이 패키지에 필요한 부분: scheme(소문자로), authority의 hostname.
   *scheme·*host는 호출자 free. scheme이 없으면 "". */
static toulmin_error *parse_url(const char *url, char **scheme, char **host) {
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
    if (!*scheme) return toulmin_errorf("out of memory");
    for (char *p = *scheme; *p; p++)
        if (*p >= 'A' && *p <= 'Z') *p = (char)(*p + 32);
    if (strncmp(rest, "//", 2) != 0) {
        *host = strdup("");
        return *host ? NULL : toulmin_errorf("out of memory");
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
    return *host ? NULL : toulmin_errorf("out of memory");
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

bool tangostd__google_allowed_tokeninfo_url(const char *url, toulmin_error **parse_err) {
    if (parse_err) *parse_err = NULL;
    char *scheme = NULL, *host = NULL;
    toulmin_error *e = parse_url(url, &scheme, &host);
    if (e) {
        if (parse_err) *parse_err = e;
        else toulmin_error_free(e);
        return false;
    }
    bool ok = false;
    if (strcmp(scheme, "https") == 0) ok = true;
    else if (strcmp(scheme, "http") == 0) ok = strcmp(host, "localhost") == 0 || is_loopback_ip(host);
    free(scheme);
    free(host);
    return ok;
}

void tangostd__google_tokeninfo_clear(tangostd__google_tokeninfo *t) {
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
static toulmin_error *decode_tokeninfo(const char *body, size_t n, tangostd__google_tokeninfo *out) {
    toulmin_value *v = NULL;
    toulmin_error *e = tangostd__json_decode(body, n, true, &v);
    if (e) return e;
    static const char *const keys[] = {"iss", "aud", "sub", "email", "email_verified", "exp", "name"};
    char **fields[] = {&out->iss, &out->aud, &out->sub, &out->email, &out->email_verified, &out->exp, &out->name};
    toulmin_value_kind k = toulmin_value_kind_of(v);
    if (k == TOULMIN_VALUE_MAP) {
        for (size_t i = 0; i < toulmin_value_len(v) && !e; i++) {
            const char *key = toulmin_value_map_key_at(v, i);
            const toulmin_value *fv = toulmin_value_map_value_at(v, i);
            for (size_t f = 0; f < 7; f++) {
                if (!ascii_equal_fold(key, keys[f])) continue;
                if (toulmin_value_kind_of(fv) == TOULMIN_VALUE_NIL) break;
                const char *s = toulmin_value_as_string(fv, NULL);
                if (!s) {
                    e = toulmin_errorf("json: cannot unmarshal %s into Go struct field tokeninfo.%s of type string",
                                       toulmin_value_type_name(fv), keys[f]);
                    break;
                }
                char *d = strdup(s);
                if (!d) { e = toulmin_errorf("out of memory"); break; }
                free(*fields[f]);
                *fields[f] = d;
                break;
            }
        }
    } else if (k != TOULMIN_VALUE_NIL) {
        e = toulmin_errorf("json: cannot unmarshal %s into Go value of type google.tokeninfo", toulmin_value_type_name(v));
    }
    toulmin_value_release(v);
    return e;
}

toulmin_error *tangostd__google_get_tokeninfo(const char *base, const char *token, tangostd__google_tokeninfo *out) {
    memset(out, 0, sizeof *out);
    char *url = tangostd__sprintf("%s/tokeninfo?id_token=%s", base, token);
    if (!url) return toulmin_errorf("out of memory");
    toulmin_error *e = NULL;
    if (!tangostd__google_allowed_tokeninfo_url(url, &e)) {
        free(url);
        if (e) return e;
        return toulmin_errorf("google tokeninfo: base \"%s\" is neither https nor a loopback http address", base);
    }
    tangostd_google_client c;
    if (!tangostd__google_current_client(&c) || !c.get) {
        free(url);
        return toulmin_errorf("google tokeninfo: no HTTP client (tangostd_google_init not called)");
    }
    int status = 0;
    char *body = NULL;
    size_t len = 0;
    e = c.get(c.self, url, TANGOSTD__GOOGLE_REQUEST_TIMEOUT, &status, &body, &len);
    free(url);
    if (e) {
        free(body);
        return e;
    }
    if (status != 200) {
        free(body);
        return toulmin_errorf("google tokeninfo: status %d", status);
    }
    if (len > TANGOSTD__GOOGLE_MAX_BODY_LEN) len = TANGOSTD__GOOGLE_MAX_BODY_LEN;
    tangostd__google_tokeninfo info = {0};
    e = decode_tokeninfo(body ? body : "", body ? len : 0, &info);
    free(body);
    if (e) {
        tangostd__google_tokeninfo_clear(&info);
        return toulmin_error_wrap(e, "google tokeninfo: decode");
    }
    *out = info;
    return NULL;
}

static toulmin_error *unauthorized(toulmin_error *cause) { return &tangostd_errors_wrap(401, "", "", cause)->base; }

toulmin_error *tangostd_google_fetch_tokeninfo(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                               void *user_data) {
    (void)user_data;
    char *token = NULL, *env_name = NULL;
    toulmin_error *e = tangostd__arg_string(ctx, specs, n_specs, "id-token", &token);
    if (e) return e;
    e = tangostd__opt_string(ctx, specs, n_specs, "base-url-env", &env_name);
    if (e) {
        free(token);
        return e;
    }
    if (!tangostd__google_is_jwt_shape(token)) {
        free(token);
        free(env_name);
        return unauthorized(toulmin_errorf("google id token: malformed"));
    }
    char *base = tangostd__google_base_url(env_name);
    free(env_name);
    tangostd__google_tokeninfo info;
    e = base ? tangostd__google_get_tokeninfo(base, token, &info) : toulmin_errorf("out of memory");
    free(base);
    free(token);
    if (e) return unauthorized(e);
    toulmin_value *m = toulmin_value_map();
    const char *keys[] = {"iss", "aud", "sub", "email", "email-verified", "exp", "name"};
    const char *vals[] = {info.iss, info.aud, info.sub, info.email, info.email_verified, info.exp, info.name};
    bool ok = m != NULL;
    for (size_t i = 0; i < 7 && ok; i++) ok = toulmin_value_map_set(m, keys[i], toulmin_value_string(vals[i])) == TOULMIN_OK;
    tangostd__google_tokeninfo_clear(&info);
    if (!ok) {
        toulmin_value_release(m);
        return toulmin_errorf("out of memory");
    }
    return toulmin_specs_set(ctx, specs, n_specs, "tokeninfo", m);
}
