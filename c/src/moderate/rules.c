#define _POSIX_C_SOURCE 200809L
#include "moderate_internal.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"

tangine_error *tangstd__moderate_arg_num(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                          const char *name, double *out) {
    *out = 0;
    tangine_value *v = NULL;
    if (!tangine_specs_get(ctx, specs, n_specs, name, &v)) return tangine_errorf("moderate: missing input \"%s\"", name);
    double n;
    switch (tangine_value_kind_of(v)) {
    case TANGINE_VALUE_FLOAT: n = tangine_value_as_float(v); break;
    case TANGINE_VALUE_INT:   n = (double)tangine_value_as_int(v); break;
    default: {
        tangine_error *e = tangine_errorf("moderate: input \"%s\": want a number, got %s", name, tangine_value_type_name(v));
        tangine_value_release(v);
        return e;
    }
    }
    tangine_value_release(v);
    if (isnan(n) || isinf(n)) {
        tangstd__buf b = {0};
        tangstd__fmt_float(&b, n, 'g');
        char *s = tangstd__buf_take(&b);
        tangine_error *e = tangine_errorf("moderate: input \"%s\": %s is not a finite number", name, s ? s : "NaN");
        free(s);
        return e;
    }
    *out = n;
    return NULL;
}

tangine_error *tangstd__moderate_classify(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                           const char *category, double *out) {
    *out = 0;
    char *body;
    tangine_error *err = tangstd__arg_string(ctx, specs, n_specs, "body", &body);
    if (err) return err;
    const tangstd_moderate_classifier *c;
    tangine_value *cv = NULL;
    const tangstd_moderate_classifier_spec *cs = tangstd__moderate_classifier_spec_of(specs, n_specs);
    if (cs) {
        c = cs->classifier;
    } else {
        err = tangstd__arg_ptr(ctx, specs, n_specs, "classifier", TANGSTD_MODERATE_CLASSIFIER_TYPE, &cv);
        if (err) { free(body); return err; }
        c = tangine_value_ptr_data(cv);
    }
    if (!c || !c->predict) err = tangine_errorf("moderate: classifier is nil");
    else *out = c->predict(c->self, body, category);
    tangine_value_release(cv);
    free(body);
    return err;
}

/* 오류는 -1 + 오류 근거 */
static tangine_status fail(tangine_error *err, double *out_verdict, void **out_evidence) {
    *out_verdict = -1;
    *out_evidence = tangine_value_error(err);
    return TANGINE_OK;
}

static tangine_status bool_rule(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, const char *name,
                                double *out_verdict, void **out_evidence) {
    *out_evidence = NULL;
    bool b;
    tangine_error *err = tangstd__opt_bool(ctx, specs, n_specs, name, &b);
    if (err) return fail(err, out_verdict, out_evidence);
    *out_verdict = b ? 1 : -1;
    return TANGINE_OK;
}

static tangine_status channel_rule(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, const char *want,
                                   double *out_verdict, void **out_evidence) {
    *out_evidence = NULL;
    char *t;
    tangine_error *err = tangstd__arg_string(ctx, specs, n_specs, "channel-type", &t);
    if (err) return fail(err, out_verdict, out_evidence);
    *out_verdict = strcmp(t, want) == 0 ? 1 : -1;
    free(t);
    return TANGINE_OK;
}

/* score <= threshold → -1, 넘으면 1. 근거는 점수. */
tangine_status tangstd_moderate_classification_exceeds(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                    void *ud, double *out_verdict, void **out_evidence) {
    (void)ud;
    *out_evidence = NULL;
    double score, threshold;
    char *category = NULL;
    tangine_error *err = tangstd__moderate_arg_num(ctx, specs, n_specs, "threshold", &threshold);
    if (!err) err = tangstd__arg_string(ctx, specs, n_specs, "category", &category);
    if (!err) err = tangstd__moderate_classify(ctx, specs, n_specs, category, &score);
    free(category);
    if (!err && !isfinite(score)) err = tangine_errorf("invalid score");
    if (err) return fail(err, out_verdict, out_evidence);
    *out_verdict = score <= threshold ? -1 : 1;
    *out_evidence = tangine_value_float(score);
    return TANGINE_OK;
}

tangine_status tangstd_moderate_is_verified_user(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    return bool_rule(ctx, specs, n_specs, "verified", out_verdict, out_evidence);
}

tangine_status tangstd_moderate_is_trusted_user(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                 void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    *out_evidence = NULL;
    double score, min_score;
    tangine_error *err = tangstd__moderate_arg_num(ctx, specs, n_specs, "trust-score", &score);
    if (err) return fail(err, out_verdict, out_evidence);
    const tangstd_moderate_trust_score_spec *ts = tangstd__moderate_trust_score_spec_of(specs, n_specs);
    if (ts) min_score = ts->min_score;
    else if ((err = tangstd__moderate_arg_num(ctx, specs, n_specs, "min-score", &min_score)))
        return fail(err, out_verdict, out_evidence);
    *out_verdict = score < min_score ? -1 : 1;
    return TANGINE_OK;
}


tangine_status tangstd_moderate_is_news_context(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                 void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    return channel_rule(ctx, specs, n_specs, "news", out_verdict, out_evidence);
}

tangine_status tangstd_moderate_is_educational(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    return channel_rule(ctx, specs, n_specs, "education", out_verdict, out_evidence);
}

tangine_status tangstd_moderate_is_adult_channel(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    return bool_rule(ctx, specs, n_specs, "age-gated", out_verdict, out_evidence);
}

tangine_status tangstd_moderate_has_min_posts(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                               void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    *out_evidence = NULL;
    double count, min_posts;
    tangine_error *err = tangstd__moderate_arg_num(ctx, specs, n_specs, "post-count", &count);
    if (err) return fail(err, out_verdict, out_evidence);
    const tangstd_moderate_min_posts_spec *mp = tangstd__moderate_min_posts_spec_of(specs, n_specs);
    if (mp) min_posts = (double)mp->min_posts;
    else if ((err = tangstd__moderate_arg_num(ctx, specs, n_specs, "min-posts", &min_posts)))
        return fail(err, out_verdict, out_evidence);
    *out_verdict = count < min_posts ? -1 : 1;
    return TANGINE_OK;
}
