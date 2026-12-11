#define _POSIX_C_SOURCE 200809L
#include "moderate_internal.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"

toulmin_error *tangostd__moderate_arg_num(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                          const char *name, double *out) {
    *out = 0;
    toulmin_value *v = NULL;
    if (!toulmin_specs_get(ctx, specs, n_specs, name, &v)) return toulmin_errorf("moderate: missing input \"%s\"", name);
    double n;
    switch (toulmin_value_kind_of(v)) {
    case TOULMIN_VALUE_FLOAT: n = toulmin_value_as_float(v); break;
    case TOULMIN_VALUE_INT:   n = (double)toulmin_value_as_int(v); break;
    default: {
        toulmin_error *e = toulmin_errorf("moderate: input \"%s\": want a number, got %s", name, toulmin_value_type_name(v));
        toulmin_value_release(v);
        return e;
    }
    }
    toulmin_value_release(v);
    if (isnan(n) || isinf(n)) {
        tangostd__buf b = {0};
        tangostd__fmt_float(&b, n, 'g');
        char *s = tangostd__buf_take(&b);
        toulmin_error *e = toulmin_errorf("moderate: input \"%s\": %s is not a finite number", name, s ? s : "NaN");
        free(s);
        return e;
    }
    *out = n;
    return NULL;
}

toulmin_error *tangostd__moderate_classify(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                           const char *category, double *out) {
    *out = 0;
    char *body;
    toulmin_error *err = tangostd__arg_string(ctx, specs, n_specs, "body", &body);
    if (err) return err;
    const tangostd_moderate_classifier *c;
    toulmin_value *cv = NULL;
    const tangostd_moderate_classifier_spec *cs = tangostd__moderate_classifier_spec_of(specs, n_specs);
    if (cs) {
        c = cs->classifier;
    } else {
        err = tangostd__arg_ptr(ctx, specs, n_specs, "classifier", TANGOSTD_MODERATE_CLASSIFIER_TYPE, &cv);
        if (err) { free(body); return err; }
        c = toulmin_value_ptr_data(cv);
    }
    if (!c || !c->predict) err = toulmin_errorf("moderate: classifier is nil");
    else *out = c->predict(c->self, body, category);
    toulmin_value_release(cv);
    free(body);
    return err;
}

/* 오류는 -1 + 오류 근거 */
static toulmin_status fail(toulmin_error *err, double *out_verdict, void **out_evidence) {
    *out_verdict = -1;
    *out_evidence = toulmin_value_error(err);
    return TOULMIN_OK;
}

static toulmin_status bool_rule(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, const char *name,
                                double *out_verdict, void **out_evidence) {
    *out_evidence = NULL;
    bool b;
    toulmin_error *err = tangostd__opt_bool(ctx, specs, n_specs, name, &b);
    if (err) return fail(err, out_verdict, out_evidence);
    *out_verdict = b ? 1 : -1;
    return TOULMIN_OK;
}

static toulmin_status channel_rule(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, const char *want,
                                   double *out_verdict, void **out_evidence) {
    *out_evidence = NULL;
    char *t;
    toulmin_error *err = tangostd__arg_string(ctx, specs, n_specs, "channel-type", &t);
    if (err) return fail(err, out_verdict, out_evidence);
    *out_verdict = strcmp(t, want) == 0 ? 1 : -1;
    free(t);
    return TOULMIN_OK;
}

/* score <= threshold → -1, 넘으면 1. 근거는 점수. */
static toulmin_status classify_rule(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                    const char *category, double threshold, double *out_verdict, void **out_evidence) {
    *out_evidence = NULL;
    double score;
    toulmin_error *err = tangostd__moderate_classify(ctx, specs, n_specs, category, &score);
    if (err) return fail(err, out_verdict, out_evidence);
    *out_verdict = score <= threshold ? -1 : 1;
    *out_evidence = toulmin_value_float(score);
    return TOULMIN_OK;
}

toulmin_status tangostd_moderate_is_verified_user(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    return bool_rule(ctx, specs, n_specs, "verified", out_verdict, out_evidence);
}

toulmin_status tangostd_moderate_is_trusted_user(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                 void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    *out_evidence = NULL;
    double score, min_score;
    toulmin_error *err = tangostd__moderate_arg_num(ctx, specs, n_specs, "trust-score", &score);
    if (err) return fail(err, out_verdict, out_evidence);
    const tangostd_moderate_trust_score_spec *ts = tangostd__moderate_trust_score_spec_of(specs, n_specs);
    if (ts) min_score = ts->min_score;
    else if ((err = tangostd__moderate_arg_num(ctx, specs, n_specs, "min-score", &min_score)))
        return fail(err, out_verdict, out_evidence);
    *out_verdict = score < min_score ? -1 : 1;
    return TOULMIN_OK;
}

toulmin_status tangostd_moderate_contains_hate_speech(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                      void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    return classify_rule(ctx, specs, n_specs, "hate_speech", 0.8, out_verdict, out_evidence);
}

toulmin_status tangostd_moderate_contains_spam(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                               void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    return classify_rule(ctx, specs, n_specs, "spam", 0.7, out_verdict, out_evidence);
}

toulmin_status tangostd_moderate_contains_nsfw(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                               void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    return classify_rule(ctx, specs, n_specs, "nsfw", 0.8, out_verdict, out_evidence);
}

toulmin_status tangostd_moderate_is_news_context(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                 void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    return channel_rule(ctx, specs, n_specs, "news", out_verdict, out_evidence);
}

toulmin_status tangostd_moderate_is_educational(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    return channel_rule(ctx, specs, n_specs, "education", out_verdict, out_evidence);
}

toulmin_status tangostd_moderate_is_adult_channel(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    return bool_rule(ctx, specs, n_specs, "age-gated", out_verdict, out_evidence);
}

toulmin_status tangostd_moderate_has_min_posts(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                               void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    *out_evidence = NULL;
    double count, min_posts;
    toulmin_error *err = tangostd__moderate_arg_num(ctx, specs, n_specs, "post-count", &count);
    if (err) return fail(err, out_verdict, out_evidence);
    const tangostd_moderate_min_posts_spec *mp = tangostd__moderate_min_posts_spec_of(specs, n_specs);
    if (mp) min_posts = (double)mp->min_posts;
    else if ((err = tangostd__moderate_arg_num(ctx, specs, n_specs, "min-posts", &min_posts)))
        return fail(err, out_verdict, out_evidence);
    *out_verdict = count < min_posts ? -1 : 1;
    return TOULMIN_OK;
}
