#define _POSIX_C_SOURCE 200809L
#include "moderate_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"

/* 규칙 ID용 정체성 문자열: Go ruleID의 SpecName + json.Marshal(spec). 수는 encoding/json 표기,
   Marshal이 실패하는 NaN·무한은 Go처럼 %+v 꼴(Name&{Field:값})로 둔다. */
static void id_with_float(char *dst, size_t cap, const char *name, const char *field, double f) {
    tangstd__buf b = {0};
    tangine_value *v = tangine_value_float(f);
    tangstd__buf_printf(&b, "%s{\"%s\":", name, field);
    tangine_error *e = v ? tangstd__json_encode(&b, v, NULL) : tangine_errorf("out of memory");
    tangine_value_release(v);
    tangstd__buf_putc(&b, '}');
    if (e) {
        tangine_error_free(e);
        tangstd__buf_free(&b);
        tangstd__buf_printf(&b, "%s&{%s:", name, field);
        tangstd__fmt_float(&b, f, 'g');
        tangstd__buf_putc(&b, '}');
    }
    char *s = tangstd__buf_take(&b);
    snprintf(dst, cap, "%s", s ? s : name);
    free(s);
}

/* --- ClassifierSpec --- */

static const char *classifier_name(const tangine_spec *s) { (void)s; return "ClassifierSpec"; }
static tangine_status classifier_validate(const tangine_spec *s) {
    const tangstd_moderate_classifier_spec *c = s->data;
    return c->classifier ? TANGINE_OK : TANGINE_ERR_INVALID_ARG;
}
/* Go는 구체 Classifier의 공개 필드를 Marshal한다. C는 필드를 모르므로 {}(nil이면 null)로 둔다. */
static const char *classifier_id(const tangine_spec *s) {
    tangstd_moderate_classifier_spec *c = s->data;
    snprintf(c->id_buf, sizeof c->id_buf, "ClassifierSpec{\"Classifier\":%s}", c->classifier ? "{}" : "null");
    return c->id_buf;
}

void tangstd_moderate_classifier_spec_init(tangstd_moderate_classifier_spec *s, const tangstd_moderate_classifier *c) {
    memset(s, 0, sizeof *s);
    s->base.name = classifier_name;
    s->base.validate = classifier_validate;
    s->base.id = classifier_id;
    s->base.data = s;
    s->classifier = c;
}

const char *tangstd_moderate_classifier_spec_spec_name(const tangstd_moderate_classifier_spec *s) {
    (void)s;
    return "ClassifierSpec";
}

tangine_error *tangstd_moderate_classifier_spec_validate(const tangstd_moderate_classifier_spec *s) {
    if (!s->classifier) return tangine_errorf("ClassifierSpec: Classifier must not be nil");
    return NULL;
}

/* --- TrustScoreSpec --- */

static const char *trust_name(const tangine_spec *s) { (void)s; return "TrustScoreSpec"; }
static tangine_status trust_validate(const tangine_spec *s) {
    const tangstd_moderate_trust_score_spec *t = s->data;
    return (t->min_score < 0 || t->min_score > 1) ? TANGINE_ERR_INVALID_ARG : TANGINE_OK;
}
static const char *trust_id(const tangine_spec *s) {
    tangstd_moderate_trust_score_spec *t = s->data;
    id_with_float(t->id_buf, sizeof t->id_buf, "TrustScoreSpec", "MinScore", t->min_score);
    return t->id_buf;
}

void tangstd_moderate_trust_score_spec_init(tangstd_moderate_trust_score_spec *s, double min_score) {
    memset(s, 0, sizeof *s);
    s->base.name = trust_name;
    s->base.validate = trust_validate;
    s->base.id = trust_id;
    s->base.data = s;
    s->min_score = min_score;
}

const char *tangstd_moderate_trust_score_spec_spec_name(const tangstd_moderate_trust_score_spec *s) {
    (void)s;
    return "TrustScoreSpec";
}

tangine_error *tangstd_moderate_trust_score_spec_validate(const tangstd_moderate_trust_score_spec *s) {
    if (s->min_score < 0 || s->min_score > 1)
        return tangine_errorf("TrustScoreSpec: MinScore must be between 0 and 1, got %f", s->min_score);
    return NULL;
}

/* --- MinPostsSpec --- */

static const char *min_posts_name(const tangine_spec *s) { (void)s; return "MinPostsSpec"; }
static tangine_status min_posts_validate(const tangine_spec *s) {
    const tangstd_moderate_min_posts_spec *m = s->data;
    return m->min_posts < 0 ? TANGINE_ERR_INVALID_ARG : TANGINE_OK;
}
static const char *min_posts_id(const tangine_spec *s) {
    tangstd_moderate_min_posts_spec *m = s->data;
    snprintf(m->id_buf, sizeof m->id_buf, "MinPostsSpec{\"MinPosts\":%lld}", (long long)m->min_posts);
    return m->id_buf;
}

void tangstd_moderate_min_posts_spec_init(tangstd_moderate_min_posts_spec *s, int64_t min_posts) {
    memset(s, 0, sizeof *s);
    s->base.name = min_posts_name;
    s->base.validate = min_posts_validate;
    s->base.id = min_posts_id;
    s->base.data = s;
    s->min_posts = min_posts;
}

const char *tangstd_moderate_min_posts_spec_spec_name(const tangstd_moderate_min_posts_spec *s) {
    (void)s;
    return "MinPostsSpec";
}

tangine_error *tangstd_moderate_min_posts_spec_validate(const tangstd_moderate_min_posts_spec *s) {
    if (s->min_posts < 0)
        return tangine_errorf("MinPostsSpec: MinPosts must be non-negative, got %lld", (long long)s->min_posts);
    return NULL;
}

/* --- specOf --- */

static const void *spec_of(tangine_spec *const *specs, size_t n, const char *(*name)(const tangine_spec *)) {
    for (size_t i = 0; specs && i < n; i++)
        if (specs[i] && specs[i]->name == name) return specs[i]->data;
    return NULL;
}

const tangstd_moderate_classifier_spec *tangstd__moderate_classifier_spec_of(tangine_spec *const *specs, size_t n) {
    return spec_of(specs, n, classifier_name);
}
const tangstd_moderate_trust_score_spec *tangstd__moderate_trust_score_spec_of(tangine_spec *const *specs, size_t n) {
    return spec_of(specs, n, trust_name);
}
const tangstd_moderate_min_posts_spec *tangstd__moderate_min_posts_spec_of(tangine_spec *const *specs, size_t n) {
    return spec_of(specs, n, min_posts_name);
}
