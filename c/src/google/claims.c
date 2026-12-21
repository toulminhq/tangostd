#define _POSIX_C_SOURCE 200809L
#include "google_internal.h"
#include "../internal/internal.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

/* 클레임 판정: claim, claimsFact, claimsExp, identityParts, 규칙 7개, claimsGraph, firstRebuttal, checkClaims. */

static bool is_space(unsigned char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r'; }

char *tangstd__google_trim_space(const char *s) {
    if (!s) s = "";
    size_t b = 0, e = strlen(s);
    while (b < e && is_space((unsigned char)s[b])) b++;
    while (e > b && is_space((unsigned char)s[e - 1])) e--;
    return strndup(s + b, e - b);
}

const char *tangstd__google_claim(const tangine_value *m, const char *key) {
    tangine_value *v = NULL;
    if (tangine_value_kind_of(m) != TANGINE_VALUE_MAP || !tangine_value_map_get(m, key, &v)) return "";
    const char *s = tangine_value_as_string(v, NULL);
    return s ? s : "";
}

const char *tangstd__google_claims_fact(tangine_context *ctx, const char *key) {
    return tangstd__google_claim(ctx->get(ctx, "tokeninfo"), key);
}

/* strconv.ParseInt(s, 10, 64) */
static bool parse_int64(const char *s, int64_t *out) {
    const char *p = s;
    if (*p == '+' || *p == '-') p++;
    if (!*p) return false;
    for (const char *q = p; *q; q++)
        if (*q < '0' || *q > '9') return false;
    errno = 0;
    char *end = NULL;
    long long v = strtoll(s, &end, 10);
    if (errno == ERANGE || *end) return false;
    *out = (int64_t)v;
    return true;
}

bool tangstd__google_claims_exp(tangine_context *ctx, int64_t *exp) {
    *exp = 0;
    char *t = tangstd__google_trim_space(tangstd__google_claims_fact(ctx, "exp"));
    if (!t) return false;
    bool ok = parse_int64(t, exp);
    if (!ok) *exp = 0;
    free(t);
    return ok;
}

bool tangstd__google_identity_parts(const char *sub, const char *email, char **out_sub, char **out_email,
                                     long *out_at) {
    char *s = tangstd__google_trim_space(sub);
    char *e = tangstd__google_trim_space(email);
    long at = -1;
    bool ok = false;
    if (s && e) {
        for (char *p = e; *p; p++)
            if (*p >= 'A' && *p <= 'Z') *p = (char)(*p + 32);
        char *last = strrchr(e, '@');
        at = last ? (long)(last - e) : -1;
        size_t el = strlen(e), sl = strlen(s);
        ok = sl > 0 && at > 0 && (size_t)at < el - 1 && el <= 255 && sl <= 255;
    }
    if (out_sub) *out_sub = s; else free(s);
    if (out_email) *out_email = e; else free(e);
    if (out_at) *out_at = at;
    return ok;
}

/* 규칙: (1 + error 근거) 또는 (-1, nil) */
static tangine_status reject(double *v, void **ev, const char *msg) {
    *v = 1;
    *ev = tangine_value_error(tangine_errorf("%s", msg));
    return TANGINE_OK;
}
static tangine_status pass(double *v, void **ev) {
    *v = -1;
    *ev = NULL;
    return TANGINE_OK;
}

static tangine_status google_vouches(tangine_context *ctx, tangine_spec *const *specs, size_t n, void *ud, double *v,
                                     void **ev) {
    (void)ctx, (void)specs, (void)n, (void)ud;
    *v = 1;
    *ev = NULL;
    return TANGINE_OK;
}

static tangine_status audience_mismatch(tangine_context *ctx, tangine_spec *const *specs, size_t n, void *ud,
                                        double *v, void **ev) {
    (void)specs, (void)n, (void)ud;
    const char *id = tangine_value_as_string(ctx->get(ctx, "client-id"), NULL);
    if (id && strcmp(tangstd__google_claims_fact(ctx, "aud"), id) == 0) return pass(v, ev);
    return reject(v, ev, "google: audience mismatch");
}

static tangine_status unexpected_issuer(tangine_context *ctx, tangine_spec *const *specs, size_t n, void *ud,
                                        double *v, void **ev) {
    (void)specs, (void)n, (void)ud;
    const char *iss = tangstd__google_claims_fact(ctx, "iss");
    if (strcmp(iss, "accounts.google.com") == 0 || strcmp(iss, "https://accounts.google.com") == 0) return pass(v, ev);
    return reject(v, ev, "google: unexpected issuer");
}

static tangine_status invalid_exp(tangine_context *ctx, tangine_spec *const *specs, size_t n, void *ud, double *v,
                                  void **ev) {
    (void)specs, (void)n, (void)ud;
    int64_t exp;
    if (tangstd__google_claims_exp(ctx, &exp)) return pass(v, ev);
    return reject(v, ev, "google: invalid exp");
}

static tangine_status token_expired(tangine_context *ctx, tangine_spec *const *specs, size_t n, void *ud, double *v,
                                    void **ev) {
    (void)specs, (void)n, (void)ud;
    int64_t exp;
    bool ok = tangstd__google_claims_exp(ctx, &exp);
    int64_t now = tangine_value_as_int(ctx->get(ctx, "now"));
    if (!ok || now < exp) return pass(v, ev);
    return reject(v, ev, "google: token expired");
}

static tangine_status email_not_verified(tangine_context *ctx, tangine_spec *const *specs, size_t n, void *ud,
                                         double *v, void **ev) {
    (void)specs, (void)n, (void)ud;
    if (strcmp(tangstd__google_claims_fact(ctx, "email-verified"), "true") == 0) return pass(v, ev);
    return reject(v, ev, "google: email not verified");
}

static tangine_status missing_identity(tangine_context *ctx, tangine_spec *const *specs, size_t n, void *ud,
                                       double *v, void **ev) {
    (void)specs, (void)n, (void)ud;
    if (tangstd__google_identity_parts(tangstd__google_claims_fact(ctx, "sub"),
                                        tangstd__google_claims_fact(ctx, "email"), NULL, NULL, NULL))
        return pass(v, ev);
    return reject(v, ev, "google: missing subject or email");
}

const tangstd__google_rules tangstd__google_rule_table = {
    google_vouches, audience_mismatch, unexpected_issuer, invalid_exp, token_expired, email_not_verified, missing_identity,
};

tangine_graph *tangstd__google_new_claims_graph(void) {
    tangine_graph *g = tangine_graph_create("google:claims");
    if (!g) return NULL;
    tangine_graph_set_evidence_destructor(g, tangine_value_release);
    tangine_rule *vouched = tangine_graph_rule_verdict(g, google_vouches, NULL);
    tangine_verdict_func counters[] = {audience_mismatch, unexpected_issuer, invalid_exp,
                                       token_expired,     email_not_verified, missing_identity};
    for (size_t i = 0; i < sizeof counters / sizeof counters[0]; i++)
        tangine_rule_attacks(tangine_graph_counter_verdict(g, counters[i], NULL), vouched);
    return g;
}

tangine_graph *(*tangstd__google_claims_graph)(void) = tangstd__google_new_claims_graph;

tangine_error *tangstd__google_first_rebuttal(const tangine_trace_entry *trace, size_t n) {
    for (size_t i = 0; i < n; i++) {
        const tangine_value *ev = trace[i].evidence;
        if (tangine_value_kind_of(ev) == TANGINE_VALUE_ERROR && trace[i].role && strcmp(trace[i].role, "counter") == 0 &&
            trace[i].activated)
            return tangine_errorf("%s", tangine_error_message(tangine_value_as_error(ev)));
    }
    return tangine_errorf("google: claims rejected");
}

/* name을 UTF-8 글자 max개로 자른다(제자리) */
static void cut_runes(char *s, size_t max) {
    size_t runes = 0;
    for (size_t i = 0; s[i]; i++) {
        if (((unsigned char)s[i] & 0xC0) == 0x80) continue;
        if (runes == max) { s[i] = '\0'; return; }
        runes++;
    }
}

static char *display_name(const char *raw, const char *email, long at) {
    char *name = tangstd__google_trim_space(raw);
    if (name && !*name && email && at >= 0) {
        free(name);
        name = strndup(email, (size_t)at);
    }
    if (name) cut_runes(name, 100);
    return name;
}

static tangine_status set_str(tangine_value *m, const char *k, const char *s) {
    return tangine_value_map_set(m, k, tangine_value_string(s));
}

tangine_error *tangstd__google_check_claims(const tangine_value *info, const char *client_id, tangine_value **out) {
    *out = NULL;
    if (!client_id || !*client_id) return tangine_errorf("google: client id is not configured");
    tangine_context *ctx = tangine_map_context_create();
    if (!ctx) return tangine_errorf("out of memory");
    tangine_map_context_set_value_destructor(ctx, tangine_value_release);
    ctx->set(ctx, "tokeninfo", info ? tangine_value_retain((tangine_value *)info) : tangine_value_nil());
    ctx->set(ctx, "client-id", tangine_value_string(client_id));
    ctx->set(ctx, "now", tangine_value_int(tangstd__now() / 1000000000));

    tangine_error *err = NULL;
    tangine_eval_result *res = NULL;
    tangine_graph *g = tangstd__google_claims_graph();
    tangine_eval_option opt = {.trace=true};
    if (!g) {
        err = tangine_errorf("out of memory");
        goto done;
    }
    if (tangine_graph_evaluate(g, ctx, &opt, &res) != TANGINE_OK) {
        const char *m = tangine_graph_last_error(g);
        err = tangine_errorf("%s", m ? m : "tangine: evaluate failed");
        goto done;
    }
    if (res->verdict <= 0) {
        err = tangstd__google_first_rebuttal(res->trace, res->n_trace);
        goto done;
    }
    char *sub = NULL, *email = NULL;
    long at = 0;
    tangstd__google_identity_parts(tangstd__google_claim(info, "sub"), tangstd__google_claim(info, "email"), &sub,
                                    &email, &at);
    char *name = display_name(tangstd__google_claim(info, "name"), email, at);
    tangine_value *m = tangine_value_map();
    if (!sub || !email || !name || !m) {
        err = tangine_errorf("out of memory");
        tangine_value_release(m);
    } else {
        if (set_str(m, "sub", sub) != TANGINE_OK || set_str(m, "email", email) != TANGINE_OK ||
            set_str(m, "display-name", name) != TANGINE_OK) {
            err = tangine_errorf("out of memory");
            tangine_value_release(m);
        } else {
            *out = m;
        }
    }
    free(sub);
    free(email);
    free(name);
done:
    tangine_eval_result_destroy(res);
    tangine_graph_destroy(g);
    tangine_map_context_destroy(ctx);
    return err;
}
