#define _POSIX_C_SOURCE 200809L
#include "google_internal.h"
#include "../internal/internal.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

/* 클레임 판정: claim, claimsFact, claimsExp, identityParts, 규칙 7개, claimsGraph, firstRebuttal, checkClaims. */

static bool is_space(unsigned char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r'; }

char *tangostd__google_trim_space(const char *s) {
    if (!s) s = "";
    size_t b = 0, e = strlen(s);
    while (b < e && is_space((unsigned char)s[b])) b++;
    while (e > b && is_space((unsigned char)s[e - 1])) e--;
    return strndup(s + b, e - b);
}

const char *tangostd__google_claim(const toulmin_value *m, const char *key) {
    toulmin_value *v = NULL;
    if (toulmin_value_kind_of(m) != TOULMIN_VALUE_MAP || !toulmin_value_map_get(m, key, &v)) return "";
    const char *s = toulmin_value_as_string(v, NULL);
    return s ? s : "";
}

const char *tangostd__google_claims_fact(toulmin_context *ctx, const char *key) {
    return tangostd__google_claim(ctx->get(ctx, "tokeninfo"), key);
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

bool tangostd__google_claims_exp(toulmin_context *ctx, int64_t *exp) {
    *exp = 0;
    char *t = tangostd__google_trim_space(tangostd__google_claims_fact(ctx, "exp"));
    if (!t) return false;
    bool ok = parse_int64(t, exp);
    if (!ok) *exp = 0;
    free(t);
    return ok;
}

bool tangostd__google_identity_parts(const char *sub, const char *email, char **out_sub, char **out_email,
                                     long *out_at) {
    char *s = tangostd__google_trim_space(sub);
    char *e = tangostd__google_trim_space(email);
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
static toulmin_status reject(double *v, void **ev, const char *msg) {
    *v = 1;
    *ev = toulmin_value_error(toulmin_errorf("%s", msg));
    return TOULMIN_OK;
}
static toulmin_status pass(double *v, void **ev) {
    *v = -1;
    *ev = NULL;
    return TOULMIN_OK;
}

static toulmin_status google_vouches(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, void *ud, double *v,
                                     void **ev) {
    (void)ctx, (void)specs, (void)n, (void)ud;
    *v = 1;
    *ev = NULL;
    return TOULMIN_OK;
}

static toulmin_status audience_mismatch(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, void *ud,
                                        double *v, void **ev) {
    (void)specs, (void)n, (void)ud;
    const char *id = toulmin_value_as_string(ctx->get(ctx, "client-id"), NULL);
    if (id && strcmp(tangostd__google_claims_fact(ctx, "aud"), id) == 0) return pass(v, ev);
    return reject(v, ev, "google: audience mismatch");
}

static toulmin_status unexpected_issuer(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, void *ud,
                                        double *v, void **ev) {
    (void)specs, (void)n, (void)ud;
    const char *iss = tangostd__google_claims_fact(ctx, "iss");
    if (strcmp(iss, "accounts.google.com") == 0 || strcmp(iss, "https://accounts.google.com") == 0) return pass(v, ev);
    return reject(v, ev, "google: unexpected issuer");
}

static toulmin_status invalid_exp(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, void *ud, double *v,
                                  void **ev) {
    (void)specs, (void)n, (void)ud;
    int64_t exp;
    if (tangostd__google_claims_exp(ctx, &exp)) return pass(v, ev);
    return reject(v, ev, "google: invalid exp");
}

static toulmin_status token_expired(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, void *ud, double *v,
                                    void **ev) {
    (void)specs, (void)n, (void)ud;
    int64_t exp;
    bool ok = tangostd__google_claims_exp(ctx, &exp);
    int64_t now = toulmin_value_as_int(ctx->get(ctx, "now"));
    if (!ok || now < exp) return pass(v, ev);
    return reject(v, ev, "google: token expired");
}

static toulmin_status email_not_verified(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, void *ud,
                                         double *v, void **ev) {
    (void)specs, (void)n, (void)ud;
    if (strcmp(tangostd__google_claims_fact(ctx, "email-verified"), "true") == 0) return pass(v, ev);
    return reject(v, ev, "google: email not verified");
}

static toulmin_status missing_identity(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, void *ud,
                                       double *v, void **ev) {
    (void)specs, (void)n, (void)ud;
    if (tangostd__google_identity_parts(tangostd__google_claims_fact(ctx, "sub"),
                                        tangostd__google_claims_fact(ctx, "email"), NULL, NULL, NULL))
        return pass(v, ev);
    return reject(v, ev, "google: missing subject or email");
}

const tangostd__google_rules tangostd__google_rule_table = {
    google_vouches, audience_mismatch, unexpected_issuer, invalid_exp, token_expired, email_not_verified, missing_identity,
};

toulmin_graph *tangostd__google_new_claims_graph(void) {
    toulmin_graph *g = toulmin_graph_create("google:claims");
    if (!g) return NULL;
    toulmin_graph_set_evidence_destructor(g, toulmin_value_release);
    toulmin_rule *vouched = toulmin_graph_rule_verdict(g, google_vouches, NULL);
    toulmin_verdict_func counters[] = {audience_mismatch, unexpected_issuer, invalid_exp,
                                       token_expired,     email_not_verified, missing_identity};
    for (size_t i = 0; i < sizeof counters / sizeof counters[0]; i++)
        toulmin_rule_attacks(toulmin_graph_counter_verdict(g, counters[i], NULL), vouched);
    return g;
}

toulmin_graph *(*tangostd__google_claims_graph)(void) = tangostd__google_new_claims_graph;

toulmin_error *tangostd__google_first_rebuttal(const toulmin_trace_entry *trace, size_t n) {
    for (size_t i = 0; i < n; i++) {
        const toulmin_value *ev = trace[i].evidence;
        if (toulmin_value_kind_of(ev) == TOULMIN_VALUE_ERROR && trace[i].role && strcmp(trace[i].role, "counter") == 0 &&
            trace[i].activated)
            return toulmin_errorf("%s", toulmin_error_message(toulmin_value_as_error(ev)));
    }
    return toulmin_errorf("google: claims rejected");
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

static toulmin_status set_str(toulmin_value *m, const char *k, const char *s) {
    return toulmin_value_map_set(m, k, toulmin_value_string(s));
}

toulmin_error *tangostd__google_check_claims(const toulmin_value *info, const char *client_id, toulmin_value **out) {
    *out = NULL;
    if (!client_id || !*client_id) return toulmin_errorf("google: client id is not configured");
    toulmin_context *ctx = toulmin_map_context_create();
    if (!ctx) return toulmin_errorf("out of memory");
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    ctx->set(ctx, "tokeninfo", info ? toulmin_value_retain((toulmin_value *)info) : toulmin_value_nil());
    ctx->set(ctx, "client-id", toulmin_value_string(client_id));
    ctx->set(ctx, "now", toulmin_value_int(tangostd__now() / 1000000000));

    toulmin_error *err = NULL;
    toulmin_results *res = NULL;
    toulmin_graph *g = tangostd__google_claims_graph();
    toulmin_eval_option opt = {TOULMIN_MATRIX, true, false};
    if (!g) {
        err = toulmin_errorf("out of memory");
        goto done;
    }
    if (toulmin_graph_evaluate(g, ctx, &opt, &res) != TOULMIN_OK) {
        const char *m = toulmin_graph_last_error(g);
        err = toulmin_errorf("%s", m ? m : "toulmin: evaluate failed");
        goto done;
    }
    size_t nr = 0;
    const toulmin_eval_result *items = toulmin_results_items(res, &nr);
    if (nr == 0 || items[0].verdict <= 0) {
        err = nr ? tangostd__google_first_rebuttal(items[0].trace, items[0].n_trace)
                 : tangostd__google_first_rebuttal(NULL, 0);
        goto done;
    }
    char *sub = NULL, *email = NULL;
    long at = 0;
    tangostd__google_identity_parts(tangostd__google_claim(info, "sub"), tangostd__google_claim(info, "email"), &sub,
                                    &email, &at);
    char *name = tangostd__google_trim_space(tangostd__google_claim(info, "name"));
    if (name && !*name && email && at >= 0) {
        free(name);
        name = strndup(email, (size_t)at);
    }
    toulmin_value *m = toulmin_value_map();
    if (!sub || !email || !name || !m) {
        err = toulmin_errorf("out of memory");
        toulmin_value_release(m);
    } else {
        cut_runes(name, 100);
        if (set_str(m, "sub", sub) != TOULMIN_OK || set_str(m, "email", email) != TOULMIN_OK ||
            set_str(m, "display-name", name) != TOULMIN_OK) {
            err = toulmin_errorf("out of memory");
            toulmin_value_release(m);
        } else {
            *out = m;
        }
    }
    free(sub);
    free(email);
    free(name);
done:
    toulmin_results_destroy(res);
    toulmin_graph_destroy(g);
    toulmin_map_context_destroy(ctx);
    return err;
}
