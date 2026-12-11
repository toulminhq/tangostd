#define _POSIX_C_SOURCE 200809L
#include <tangostd/moderate.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "../../src/moderate/moderate_internal.h"
#include "test.h"

/* --- mockClassifier: 범주 → 점수(없으면 0) --- */
typedef struct { const char *cat; double score; } mock_classifier;
static double mock_predict(void *self, const char *text, const char *category) {
    (void)text;
    const mock_classifier *m = self;
    return (m->cat && strcmp(m->cat, category) == 0) ? m->score : 0;
}

static toulmin_context *new_ctx(void) {
    toulmin_context *ctx = toulmin_map_context_create();
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    return ctx;
}
static toulmin_spec *in_val(const char *name, toulmin_value *v) { return toulmin_in_spec_value(name, v); }
static toulmin_spec *in_path2(const char *name, const char *a, const char *b) {
    const char *p[2] = {a, b};
    return toulmin_in_spec_path(name, p, b ? 2 : 1);
}
static toulmin_value *classifier_value(tangostd_moderate_classifier *c) {
    return toulmin_value_ptr(TANGOSTD_MODERATE_CLASSIFIER_TYPE, c, NULL);
}

typedef toulmin_status (*rule_fn)(toulmin_context *, toulmin_spec *const *, size_t, void *, double *, void **);

/* 규칙을 부르고 verdict를 돌려준다. *has_ev에 근거 유무, *ev_num에 FLOAT 근거(없으면 NAN). */
static double call(rule_fn f, toulmin_context *ctx, toulmin_spec **s, size_t n, bool *has_ev, double *ev_num) {
    double v = 0;
    void *ev = NULL;
    TANGOSTD_CHECK(f(ctx, s, n, NULL, &v, &ev) == TOULMIN_OK, "rule returns OK");
    if (has_ev) *has_ev = ev != NULL;
    if (ev_num) *ev_num = toulmin_value_kind_of(ev) == TOULMIN_VALUE_FLOAT ? toulmin_value_as_float(ev) : NAN;
    toulmin_value_release(ev);
    return v;
}

/* specs를 해제한다(typed spec은 toulmin_spec_free가 건너뛴다) */
static void free_specs(toulmin_spec **s, size_t n) {
    for (size_t i = 0; i < n; i++) toulmin_spec_free(s[i]);
}

/* author·channel만 담은 Context(Moderator와 같은 맵 표현) */
static toulmin_context *ctx_with(const tangostd_moderate_author *a, const tangostd_moderate_channel *c) {
    tangostd_moderate_content_context cc = {a, c, NULL};
    return tangostd__moderate_build_context(NULL, &cc);
}
static toulmin_context *ctx_set(const char *key, toulmin_value *v) {
    toulmin_context *ctx = new_ctx();
    ctx->set(ctx, key, v);
    return ctx;
}

/* TestFuncs */
static void test_funcs(void) {
    toulmin_error *e = toulmin_registry_check(&tangostd_moderate_funcs, "src/moderate");
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    toulmin_error_free(e);
}

/* TestArgNum */
static void test_arg_num(void) {
    toulmin_context *ctx = new_ctx();
    struct { toulmin_value *v; bool ok; double want; const char *msg; } cases[] = {
        {toulmin_value_float(0.25), true, 0.25, NULL},
        {toulmin_value_int(3), true, 3, NULL},
        {toulmin_value_int(7), true, 7, NULL},
        {toulmin_value_string("x"), false, 0, "moderate: input \"n\": want a number, got string"},
        {toulmin_value_float(NAN), false, 0, "moderate: input \"n\": NaN is not a finite number"},
        {toulmin_value_float(-INFINITY), false, 0, "moderate: input \"n\": -Inf is not a finite number"},
        {toulmin_value_nil(), false, 0, "moderate: input \"n\": want a number, got <nil>"},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        toulmin_spec *s[1] = {in_val("n", cases[i].v)};
        double got = -99;
        toulmin_error *e = tangostd__moderate_arg_num(ctx, s, 1, "n", &got);
        if (cases[i].ok) ASSERT_TRUE(!e && got == cases[i].want);
        else ASSERT_STR_EQ(toulmin_error_message(e), cases[i].msg);
        toulmin_error_free(e);
        free_specs(s, 1);
    }
    double got;
    toulmin_error *e = tangostd__moderate_arg_num(ctx, NULL, 0, "n", &got);
    ASSERT_STR_EQ(toulmin_error_message(e), "moderate: missing input \"n\"");
    toulmin_error_free(e);
    toulmin_map_context_destroy(ctx);
}

/* TestClassify */
static void test_classify(void) {
    toulmin_context *ctx = new_ctx();
    mock_classifier mock = {"spam", 0.9};
    tangostd_moderate_classifier mc = {mock_predict, &mock};
    tangostd_moderate_classifier_spec cs, empty;
    tangostd_moderate_classifier_spec_init(&cs, &mc);
    tangostd_moderate_classifier_spec_init(&empty, NULL);
    toulmin_spec *body = in_val("body", toulmin_value_string("buy now"));
    toulmin_spec *cin = in_val("classifier", classifier_value(&mc));
    toulmin_spec *cnil = in_val("classifier", toulmin_value_nil());
    double got = -1;

    toulmin_spec *s1[2] = {body, &cs.base};
    toulmin_error *e = tangostd__moderate_classify(ctx, s1, 2, "spam", &got);
    ASSERT_TRUE(!e && got == 0.9);
    toulmin_error_free(e);
    toulmin_spec *s2[2] = {cin, body};
    e = tangostd__moderate_classify(ctx, s2, 2, "nsfw", &got);
    ASSERT_TRUE(!e && got == 0);
    toulmin_error_free(e);

    toulmin_spec *s3[1] = {body};
    toulmin_spec *s4[2] = {body, cnil};
    toulmin_spec *s5[2] = {body, &empty.base};
    toulmin_spec *s6[1] = {&cs.base};
    struct { toulmin_spec **s; size_t n; } bad[] = {{s3, 1}, {s4, 2}, {s5, 2}, {s6, 1}};
    for (size_t i = 0; i < 4; i++) {
        e = tangostd__moderate_classify(ctx, bad[i].s, bad[i].n, "spam", &got);
        ASSERT_NOT_NULL(e);
        toulmin_error_free(e);
    }
    e = tangostd__moderate_classify(ctx, s5, 2, "spam", &got);
    ASSERT_STR_EQ(toulmin_error_message(e), "moderate: classifier is nil");
    toulmin_error_free(e);
    toulmin_spec_free(body);
    toulmin_spec_free(cin);
    toulmin_spec_free(cnil);
    toulmin_map_context_destroy(ctx);
}

/* TestSpecOf */
static void test_spec_of(void) {
    tangostd_moderate_trust_score_spec ts;
    tangostd_moderate_trust_score_spec_init(&ts, 0.9);
    toulmin_spec *in = in_val("trust-score", toulmin_value_float(0.5));
    toulmin_spec *s[2] = {in, &ts.base};
    ASSERT_PTR_EQ(tangostd__moderate_trust_score_spec_of(s, 2), &ts);
    ASSERT_NULL(tangostd__moderate_min_posts_spec_of(s, 2));
    ASSERT_NULL(tangostd__moderate_trust_score_spec_of(NULL, 0));
    toulmin_spec_free(in);
}

/* TestClassifierSpec_SpecName, TestTrustScoreSpec_SpecName, TestMinPostsSpec_SpecName
   TestClassifierSpec_Validate, TestTrustScoreSpec_Validate, TestMinPostsSpec_Validate */
static void test_specs(void) {
    mock_classifier mock = {NULL, 0};
    tangostd_moderate_classifier mc = {mock_predict, &mock};
    tangostd_moderate_classifier_spec c0, c1;
    tangostd_moderate_classifier_spec_init(&c0, NULL);
    tangostd_moderate_classifier_spec_init(&c1, &mc);
    ASSERT_STR_EQ(tangostd_moderate_classifier_spec_spec_name(&c1), "ClassifierSpec");
    toulmin_error *e = tangostd_moderate_classifier_spec_validate(&c0);
    ASSERT_STR_EQ(toulmin_error_message(e), "ClassifierSpec: Classifier must not be nil");
    toulmin_error_free(e);
    ASSERT_NULL(tangostd_moderate_classifier_spec_validate(&c1));
    ASSERT_STR_EQ(c1.base.id(&c1.base), "ClassifierSpec{\"Classifier\":{}}");

    tangostd_moderate_trust_score_spec t;
    tangostd_moderate_trust_score_spec_init(&t, 0.5);
    ASSERT_STR_EQ(tangostd_moderate_trust_score_spec_spec_name(&t), "TrustScoreSpec");
    ASSERT_NULL(tangostd_moderate_trust_score_spec_validate(&t));
    ASSERT_STR_EQ(t.base.id(&t.base), "TrustScoreSpec{\"MinScore\":0.5}");
    t.min_score = -0.1;
    e = tangostd_moderate_trust_score_spec_validate(&t);
    ASSERT_STR_EQ(toulmin_error_message(e), "TrustScoreSpec: MinScore must be between 0 and 1, got -0.100000");
    toulmin_error_free(e);
    t.min_score = 1.1;
    e = tangostd_moderate_trust_score_spec_validate(&t);
    ASSERT_NOT_NULL(e);
    toulmin_error_free(e);

    tangostd_moderate_min_posts_spec m;
    tangostd_moderate_min_posts_spec_init(&m, 10);
    ASSERT_STR_EQ(tangostd_moderate_min_posts_spec_spec_name(&m), "MinPostsSpec");
    ASSERT_STR_EQ(m.base.id(&m.base), "MinPostsSpec{\"MinPosts\":10}");
    m.min_posts = 5;
    ASSERT_NULL(tangostd_moderate_min_posts_spec_validate(&m));
    m.min_posts = -1;
    e = tangostd_moderate_min_posts_spec_validate(&m);
    ASSERT_STR_EQ(toulmin_error_message(e), "MinPostsSpec: MinPosts must be non-negative, got -1");
    toulmin_error_free(e);
}

/* TestBuildModerateContext */
static void test_build_context(void) {
    const char *media[1] = {"http://example.com/a.png"};
    toulmin_value *cm = toulmin_value_map();
    toulmin_value_map_set(cm, "lang", toulmin_value_string("en"));
    toulmin_value *mm = toulmin_value_map();
    toulmin_value_map_set(mm, "source", toulmin_value_string("web"));
    tangostd_moderate_content content = {"hello world", media, 1, "text", cm};
    tangostd_moderate_author a = {"u1", true, 5, 0.8};
    tangostd_moderate_channel ch = {"c1", "public", false};
    tangostd_moderate_content_context cc = {&a, &ch, mm};
    toulmin_context *ctx = tangostd__moderate_build_context(&content, &cc);
    ASSERT_NOT_NULL(ctx);
    ASSERT_STR_EQ(toulmin_value_as_string(ctx->get(ctx, "body"), NULL), "hello world");
    toulmin_value *mu = ctx->get(ctx, "mediaURLs");
    ASSERT_TRUE(mu && toulmin_value_len(mu) == 1 &&
                strcmp(toulmin_value_as_string(toulmin_value_list_at(mu, 0), NULL), media[0]) == 0);
    ASSERT_STR_EQ(toulmin_value_as_string(ctx->get(ctx, "contentType"), NULL), "text");
    ASSERT_PTR_EQ(ctx->get(ctx, "contentMetadata"), cm);
    ASSERT_PTR_EQ(ctx->get(ctx, "metadata"), mm);
    /* Go는 같은 *Author·*Channel 포인터를 담는다. C는 필드 맵이므로 필드 값을 맞춘다. */
    toulmin_value *av = ctx->get(ctx, "author"), *x = NULL;
    ASSERT_TRUE(toulmin_value_map_get(av, "ID", &x) && strcmp(toulmin_value_as_string(x, NULL), "u1") == 0);
    ASSERT_TRUE(toulmin_value_map_get(av, "Verified", &x) && toulmin_value_as_bool(x));
    ASSERT_TRUE(toulmin_value_map_get(av, "PostCount", &x) && toulmin_value_as_int(x) == 5);
    ASSERT_TRUE(toulmin_value_map_get(av, "TrustScore", &x) && toulmin_value_as_float(x) == 0.8);
    toulmin_value *cv = ctx->get(ctx, "channel");
    ASSERT_TRUE(toulmin_value_map_get(cv, "ID", &x) && strcmp(toulmin_value_as_string(x, NULL), "c1") == 0);
    ASSERT_TRUE(toulmin_value_map_get(cv, "Type", &x) && strcmp(toulmin_value_as_string(x, NULL), "public") == 0);
    ASSERT_TRUE(toulmin_value_map_get(cv, "AgeGated", &x) && !toulmin_value_as_bool(x));
    toulmin_map_context_destroy(ctx);

    /* nil author·channel·metadata도 키는 있다 */
    ctx = tangostd__moderate_build_context(NULL, NULL);
    ASSERT_TRUE(ctx && ctx->get(ctx, "author") && toulmin_value_is_nil(ctx->get(ctx, "author")));
    ASSERT_TRUE(ctx && toulmin_value_len(ctx->get(ctx, "mediaURLs")) == 0);
    toulmin_map_context_destroy(ctx);
    toulmin_value_release(cm);
    toulmin_value_release(mm);
}

/* TestIsVerifiedUser, TestIsVerifiedUserRule, TestIsVerifiedUser_NonAuthor */
static void test_is_verified_user(void) {
    toulmin_spec *path = in_path2("verified", "author", "Verified");
    for (int i = 0; i < 2; i++) {
        tangostd_moderate_author a = {NULL, i == 0, 0, 0};
        toulmin_context *ctx = ctx_with(&a, NULL);
        ASSERT_TRUE(call(tangostd_moderate_is_verified_user, ctx, &path, 1, NULL, NULL) == (i == 0 ? 1 : -1));
        toulmin_map_context_destroy(ctx);
    }
    toulmin_context *ctx = new_ctx();
    bool ev;
    toulmin_spec *t = in_val("verified", toulmin_value_bool(true));
    toulmin_spec *f = in_val("verified", toulmin_value_bool(false));
    toulmin_spec *y = in_val("verified", toulmin_value_string("yes"));
    ASSERT_TRUE(call(tangostd_moderate_is_verified_user, ctx, &t, 1, &ev, NULL) == 1 && !ev);
    ASSERT_TRUE(call(tangostd_moderate_is_verified_user, ctx, &f, 1, &ev, NULL) == -1 && !ev);
    ASSERT_TRUE(call(tangostd_moderate_is_verified_user, ctx, NULL, 0, &ev, NULL) == -1 && !ev);
    ASSERT_TRUE(call(tangostd_moderate_is_verified_user, ctx, &y, 1, &ev, NULL) == -1 && ev);
    toulmin_map_context_destroy(ctx);
    ctx = ctx_set("author", toulmin_value_string("not-an-author"));
    ASSERT_TRUE(call(tangostd_moderate_is_verified_user, ctx, &path, 1, NULL, NULL) == -1);
    toulmin_map_context_destroy(ctx);
    toulmin_spec_free(t);
    toulmin_spec_free(f);
    toulmin_spec_free(y);
    toulmin_spec_free(path);
}

/* TestIsAdultChannel, TestIsAdultChannelRule, TestIsAdultChannel_NonChannel */
static void test_is_adult_channel(void) {
    toulmin_spec *path = in_path2("age-gated", "channel", "AgeGated");
    for (int i = 0; i < 2; i++) {
        tangostd_moderate_channel c = {NULL, NULL, i == 0};
        toulmin_context *ctx = ctx_with(NULL, &c);
        ASSERT_TRUE(call(tangostd_moderate_is_adult_channel, ctx, &path, 1, NULL, NULL) == (i == 0 ? 1 : -1));
        toulmin_map_context_destroy(ctx);
    }
    toulmin_context *ctx = new_ctx();
    bool ev;
    toulmin_spec *t = in_val("age-gated", toulmin_value_bool(true));
    toulmin_spec *f = in_val("age-gated", toulmin_value_bool(false));
    toulmin_spec *y = in_val("age-gated", toulmin_value_string("yes"));
    ASSERT_TRUE(call(tangostd_moderate_is_adult_channel, ctx, &t, 1, &ev, NULL) == 1 && !ev);
    ASSERT_TRUE(call(tangostd_moderate_is_adult_channel, ctx, &f, 1, &ev, NULL) == -1 && !ev);
    ASSERT_TRUE(call(tangostd_moderate_is_adult_channel, ctx, NULL, 0, &ev, NULL) == -1 && !ev);
    ASSERT_TRUE(call(tangostd_moderate_is_adult_channel, ctx, &y, 1, &ev, NULL) == -1 && ev);
    toulmin_map_context_destroy(ctx);
    ctx = ctx_set("channel", toulmin_value_string("not-a-channel"));
    ASSERT_TRUE(call(tangostd_moderate_is_adult_channel, ctx, &path, 1, NULL, NULL) == -1);
    toulmin_map_context_destroy(ctx);
    toulmin_spec_free(t);
    toulmin_spec_free(f);
    toulmin_spec_free(y);
    toulmin_spec_free(path);
}

/* TestIsNewsContext·TestIsNewsContextRule·TestIsNewsContext_NonChannel,
   TestIsEducational·TestIsEducationalRule·TestIsEducational_Branches */
static void channel_rule_cases(rule_fn f, const char *want) {
    toulmin_spec *path = in_path2("channel-type", "channel", "Type");
    const char *types[2] = {want, "general"};
    for (int i = 0; i < 2; i++) {
        tangostd_moderate_channel c = {NULL, types[i], false};
        toulmin_context *ctx = ctx_with(NULL, &c);
        ASSERT_TRUE(call(f, ctx, &path, 1, NULL, NULL) == (i == 0 ? 1 : -1));
        toulmin_map_context_destroy(ctx);
    }
    toulmin_context *ctx = new_ctx();
    bool ev;
    toulmin_spec *m = in_val("channel-type", toulmin_value_string(want));
    toulmin_spec *g = in_val("channel-type", toulmin_value_string("general"));
    toulmin_spec *n = in_val("channel-type", toulmin_value_int(1));
    ASSERT_TRUE(call(f, ctx, &m, 1, &ev, NULL) == 1 && !ev);
    ASSERT_TRUE(call(f, ctx, &g, 1, &ev, NULL) == -1 && !ev);
    ASSERT_TRUE(call(f, ctx, NULL, 0, &ev, NULL) == -1 && ev);
    ASSERT_TRUE(call(f, ctx, &n, 1, &ev, NULL) == -1 && ev);
    toulmin_map_context_destroy(ctx);
    ctx = ctx_set("channel", toulmin_value_string("not-a-channel"));
    ASSERT_TRUE(call(f, ctx, &path, 1, NULL, NULL) == -1);
    toulmin_map_context_destroy(ctx);
    toulmin_spec_free(m);
    toulmin_spec_free(g);
    toulmin_spec_free(n);
    toulmin_spec_free(path);
}
static void test_is_news_context(void) { channel_rule_cases(tangostd_moderate_is_news_context, "news"); }
static void test_is_educational(void) { channel_rule_cases(tangostd_moderate_is_educational, "education"); }

/* TestIsTrustedUser, TestIsTrustedUserRule, TestIsTrustedUser_Branches, TestNonFinite */
static void test_is_trusted_user(void) {
    toulmin_spec *path = in_path2("trust-score", "author", "TrustScore");
    struct { double score, min, want; } tbl[] = {{0.95, 0.9, 1}, {0.5, 0.9, -1}, {0.9, 0.9, 1}};
    for (size_t i = 0; i < 3; i++) {
        tangostd_moderate_author a = {NULL, false, 0, tbl[i].score};
        tangostd_moderate_trust_score_spec ts;
        tangostd_moderate_trust_score_spec_init(&ts, tbl[i].min);
        toulmin_context *ctx = ctx_with(&a, NULL);
        toulmin_spec *s[2] = {path, &ts.base};
        ASSERT_TRUE(call(tangostd_moderate_is_trusted_user, ctx, s, 2, NULL, NULL) == tbl[i].want);
        toulmin_map_context_destroy(ctx);
    }

    toulmin_context *ctx = new_ctx();
    bool ev;
    tangostd_moderate_trust_score_spec ts;
    tangostd_moderate_trust_score_spec_init(&ts, 0.9);
    toulmin_spec *s09 = in_val("trust-score", toulmin_value_float(0.9));
    toulmin_spec *s05 = in_val("trust-score", toulmin_value_float(0.5));
    toulmin_spec *s095 = in_val("trust-score", toulmin_value_float(0.95));
    toulmin_spec *s0 = in_val("trust-score", toulmin_value_int(0));
    toulmin_spec *shigh = in_val("trust-score", toulmin_value_string("high"));
    toulmin_spec *sinf = in_val("trust-score", toulmin_value_float(INFINITY));
    toulmin_spec *m01 = in_val("min-score", toulmin_value_float(0.1));
    toulmin_spec *m09 = in_val("min-score", toulmin_value_float(0.9));
    toulmin_spec *m1 = in_val("min-score", toulmin_value_int(1));
    toulmin_spec *m05 = in_val("min-score", toulmin_value_float(0.5));
    toulmin_spec *a[2] = {s09, &ts.base}, *b[3] = {&ts.base, s05, m01}, *c[2] = {s095, m09}, *d[2] = {s0, m1};
    toulmin_spec *e1[1] = {s095}, *f[2] = {shigh, &ts.base}, *g[2] = {sinf, m05}, *h[2] = {s09, m05};
    ASSERT_TRUE(call(tangostd_moderate_is_trusted_user, ctx, a, 2, &ev, NULL) == 1 && !ev);
    ASSERT_TRUE(call(tangostd_moderate_is_trusted_user, ctx, b, 3, &ev, NULL) == -1 && !ev);
    ASSERT_TRUE(call(tangostd_moderate_is_trusted_user, ctx, c, 2, &ev, NULL) == 1 && !ev);
    ASSERT_TRUE(call(tangostd_moderate_is_trusted_user, ctx, d, 2, &ev, NULL) == -1 && !ev);
    ASSERT_TRUE(call(tangostd_moderate_is_trusted_user, ctx, e1, 1, &ev, NULL) == -1 && ev);
    ASSERT_TRUE(call(tangostd_moderate_is_trusted_user, ctx, f, 2, &ev, NULL) == -1 && ev);
    ASSERT_TRUE(call(tangostd_moderate_is_trusted_user, ctx, g, 2, &ev, NULL) == -1 && ev);
    ASSERT_TRUE(call(tangostd_moderate_is_trusted_user, ctx, h, 2, &ev, NULL) == 1);
    toulmin_map_context_destroy(ctx);
    toulmin_spec *all[] = {s09, s05, s095, s0, shigh, sinf, m01, m09, m1, m05};
    free_specs(all, sizeof all / sizeof all[0]);

    /* NoCriterion, NonAuthor */
    tangostd_moderate_author au = {NULL, false, 0, 0.95};
    ctx = ctx_with(&au, NULL);
    ASSERT_TRUE(call(tangostd_moderate_is_trusted_user, ctx, &path, 1, &ev, NULL) == -1 && ev);
    toulmin_map_context_destroy(ctx);
    ctx = ctx_set("author", toulmin_value_string("not-an-author"));
    toulmin_spec *pn[2] = {path, &ts.base};
    ASSERT_TRUE(call(tangostd_moderate_is_trusted_user, ctx, pn, 2, &ev, NULL) == -1 && ev);
    toulmin_map_context_destroy(ctx);
    toulmin_spec_free(path);
}

/* TestHasMinPosts, TestHasMinPostsRule, TestHasMinPosts_Branches */
static void test_has_min_posts(void) {
    toulmin_spec *path = in_path2("post-count", "author", "PostCount");
    struct { int64_t count, min; double want; } tbl[] = {{100, 10, 1}, {5, 10, -1}};
    for (size_t i = 0; i < 2; i++) {
        tangostd_moderate_author a = {NULL, false, tbl[i].count, 0};
        tangostd_moderate_min_posts_spec mp;
        tangostd_moderate_min_posts_spec_init(&mp, tbl[i].min);
        toulmin_context *ctx = ctx_with(&a, NULL);
        toulmin_spec *s[2] = {path, &mp.base};
        ASSERT_TRUE(call(tangostd_moderate_has_min_posts, ctx, s, 2, NULL, NULL) == tbl[i].want);
        toulmin_map_context_destroy(ctx);
    }

    toulmin_context *ctx = new_ctx();
    bool ev;
    tangostd_moderate_min_posts_spec mp;
    tangostd_moderate_min_posts_spec_init(&mp, 10);
    toulmin_spec *c10 = in_val("post-count", toulmin_value_int(10));
    toulmin_spec *c5 = in_val("post-count", toulmin_value_int(5));
    toulmin_spec *c100 = in_val("post-count", toulmin_value_int(100));
    toulmin_spec *cmany = in_val("post-count", toulmin_value_string("many"));
    toulmin_spec *m1 = in_val("min-posts", toulmin_value_int(1));
    toulmin_spec *m10 = in_val("min-posts", toulmin_value_int(10));
    toulmin_spec *a[2] = {c10, &mp.base}, *b[3] = {&mp.base, c5, m1}, *c[2] = {c100, m10}, *d[1] = {c100},
                 *e[2] = {cmany, &mp.base};
    ASSERT_TRUE(call(tangostd_moderate_has_min_posts, ctx, a, 2, &ev, NULL) == 1 && !ev);
    ASSERT_TRUE(call(tangostd_moderate_has_min_posts, ctx, b, 3, &ev, NULL) == -1 && !ev);
    ASSERT_TRUE(call(tangostd_moderate_has_min_posts, ctx, c, 2, &ev, NULL) == 1 && !ev);
    ASSERT_TRUE(call(tangostd_moderate_has_min_posts, ctx, d, 1, &ev, NULL) == -1 && ev);
    ASSERT_TRUE(call(tangostd_moderate_has_min_posts, ctx, e, 2, &ev, NULL) == -1 && ev);
    toulmin_map_context_destroy(ctx);
    toulmin_spec *all[] = {c10, c5, c100, cmany, m1, m10};
    free_specs(all, sizeof all / sizeof all[0]);

    tangostd_moderate_author au = {NULL, false, 100, 0};
    ctx = ctx_with(&au, NULL);
    ASSERT_TRUE(call(tangostd_moderate_has_min_posts, ctx, &path, 1, &ev, NULL) == -1 && ev);
    toulmin_map_context_destroy(ctx);
    ctx = ctx_set("author", toulmin_value_string("not-an-author"));
    toulmin_spec *pn[2] = {path, &mp.base};
    ASSERT_TRUE(call(tangostd_moderate_has_min_posts, ctx, pn, 2, &ev, NULL) == -1 && ev);
    toulmin_map_context_destroy(ctx);
    toulmin_spec_free(path);
}

/* TestContainsX, TestContainsXRule, TestContainsX_Branches (X = HateSpeech, Spam, NSFW) */
static void classify_rule_cases(rule_fn f, const char *cat, double threshold, double high) {
    mock_classifier mock = {cat, high};
    tangostd_moderate_classifier mc = {mock_predict, &mock};
    tangostd_moderate_classifier_spec cs;
    tangostd_moderate_classifier_spec_init(&cs, &mc);
    toulmin_spec *body_path = in_path2("body", "body", NULL);
    bool ev;
    double num;

    /* TestContainsX: body는 ctx 경로, classifier는 ClassifierSpec */
    toulmin_context *ctx = ctx_set("body", toulmin_value_string("test"));
    toulmin_spec *s[2] = {body_path, &cs.base};
    ASSERT_TRUE(call(f, ctx, s, 2, NULL, NULL) == 1);
    /* NoClassifier */
    ASSERT_TRUE(call(f, ctx, &body_path, 1, &ev, NULL) == -1 && ev);
    /* BelowThreshold */
    mock.score = 0.2;
    ASSERT_TRUE(call(f, ctx, s, 2, NULL, NULL) == -1);
    toulmin_map_context_destroy(ctx);
    /* NonStringBody */
    mock.score = high;
    ctx = ctx_set("body", toulmin_value_int(123));
    ASSERT_TRUE(call(f, ctx, s, 2, &ev, NULL) == -1 && ev);
    toulmin_map_context_destroy(ctx);

    /* Rule: 기준을 넘으면 1, 기준과 같으면 -1, 근거는 점수 */
    ctx = new_ctx();
    toulmin_spec *body = in_val("body", toulmin_value_string("text"));
    toulmin_spec *cin = in_val("classifier", classifier_value(&mc));
    mock.score = threshold + 0.01;
    toulmin_spec *r1[2] = {body, &cs.base};
    ASSERT_TRUE(call(f, ctx, r1, 2, NULL, &num) == 1 && num == threshold + 0.01);
    mock.score = threshold;
    toulmin_spec *r2[2] = {cin, body};
    ASSERT_TRUE(call(f, ctx, r2, 2, NULL, &num) == -1 && num == threshold);
    ASSERT_TRUE(call(f, ctx, &body, 1, &ev, NULL) == -1 && ev);
    toulmin_map_context_destroy(ctx);
    toulmin_spec_free(body);
    toulmin_spec_free(cin);
    toulmin_spec_free(body_path);
}
static void test_contains_hate_speech(void) { classify_rule_cases(tangostd_moderate_contains_hate_speech, "hate_speech", 0.8, 0.95); }
static void test_contains_spam(void) { classify_rule_cases(tangostd_moderate_contains_spam, "spam", 0.7, 0.9); }
static void test_contains_nsfw(void) { classify_rule_cases(tangostd_moderate_contains_nsfw, "nsfw", 0.8, 0.95); }

/* --- Review --- */

static toulmin_graph *new_graph(const char *name) {
    toulmin_graph *g = toulmin_graph_create(name);
    toulmin_graph_set_evidence_destructor(g, toulmin_value_release);
    return g;
}

/* 그래프를 Review하고 action을 돌려준다(오류면 NULL). */
static const char *review(toulmin_graph *g, const tangostd_moderate_content *c, const tangostd_moderate_content_context *cc,
                          tangostd_moderate_review_result **keep) {
    tangostd_moderate_moderator *m = tangostd_moderate_new_moderator(g);
    tangostd_moderate_review_result *r = NULL;
    toulmin_error *e = tangostd_moderate_moderator_review(m, c, cc, &r);
    if (e) fprintf(stderr, "review: %s\n", toulmin_error_message(e));
    toulmin_error_free(e);
    tangostd_moderate_moderator_free(m);
    const char *action = r ? r->action : NULL;
    if (keep) *keep = r;
    else tangostd_moderate_review_result_free(r);
    return action;
}

/* TestReview_Allow, TestReview_TraceIncluded */
static void test_review_allow(void) {
    toulmin_graph *g = new_graph("test:allow");
    toulmin_spec *v = in_path2("verified", "author", "Verified");
    toulmin_rule_with(toulmin_graph_rule_verdict(g, tangostd_moderate_is_verified_user, NULL), v);
    tangostd_moderate_content c = {.body = "hello"};
    tangostd_moderate_author a = {.verified = true};
    tangostd_moderate_channel ch = {.type = "general"};
    tangostd_moderate_content_context cc = {&a, &ch, NULL};
    tangostd_moderate_review_result *r = NULL;
    ASSERT_STR_EQ(review(g, &c, &cc, &r), TANGOSTD_MODERATE_ACTION_ALLOW);
    ASSERT_TRUE(r && r->allowed && r->n_trace > 0 && r->trace);
    tangostd_moderate_review_result_free(r);
    toulmin_graph_destroy(g);
    toulmin_spec_free(v);
}

/* TestReview_Block, TestReview_NewsDefeat */
static void test_review_block_and_news(void) {
    mock_classifier mock = {"hate_speech", 0.95};
    tangostd_moderate_classifier mc = {mock_predict, &mock};
    tangostd_moderate_classifier_spec cb;
    tangostd_moderate_classifier_spec_init(&cb, &mc);
    toulmin_spec *v = in_path2("verified", "author", "Verified");
    toulmin_spec *body = in_path2("body", "body", NULL);
    toulmin_spec *type = in_path2("channel-type", "channel", "Type");
    tangostd_moderate_author a = {.verified = true};

    for (int news = 0; news < 2; news++) {
        toulmin_graph *g = new_graph(news ? "test:news-defeat" : "test:block");
        toulmin_rule *verified = toulmin_rule_with(toulmin_graph_rule_verdict(g, tangostd_moderate_is_verified_user, NULL), v);
        toulmin_rule *hate = toulmin_graph_counter_verdict(g, tangostd_moderate_contains_hate_speech, NULL);
        toulmin_rule_with(toulmin_rule_with(hate, body), &cb.base);
        toulmin_rule_attacks(hate, verified);
        if (news) {
            toulmin_rule *n = toulmin_rule_with(toulmin_graph_except_verdict(g, tangostd_moderate_is_news_context, NULL), type);
            toulmin_rule_attacks(n, hate);
        }
        tangostd_moderate_content c = {.body = news ? "news quote with hate speech" : "hate content"};
        tangostd_moderate_channel ch = {.type = news ? "news" : "general"};
        tangostd_moderate_content_context cc = {&a, &ch, NULL};
        const char *act = review(g, &c, &cc, NULL);
        if (news) ASSERT_TRUE(act && strcmp(act, TANGOSTD_MODERATE_ACTION_BLOCK) != 0);
        else ASSERT_STR_EQ(act, TANGOSTD_MODERATE_ACTION_BLOCK);
        toulmin_graph_destroy(g);
    }
    toulmin_spec_free(v);
    toulmin_spec_free(body);
    toulmin_spec_free(type);
}

/* TestReview_SpamTrustedDefeat */
static void test_review_spam_trusted_defeat(void) {
    mock_classifier mock = {"spam", 0.9};
    tangostd_moderate_classifier mc = {mock_predict, &mock};
    tangostd_moderate_classifier_spec cb;
    tangostd_moderate_classifier_spec_init(&cb, &mc);
    tangostd_moderate_trust_score_spec ts;
    tangostd_moderate_trust_score_spec_init(&ts, 0.9);
    toulmin_spec *v = in_path2("verified", "author", "Verified");
    toulmin_spec *body = in_path2("body", "body", NULL);
    toulmin_spec *score = in_path2("trust-score", "author", "TrustScore");
    toulmin_graph *g = new_graph("test:trusted-defeat");
    toulmin_rule *verified = toulmin_rule_with(toulmin_graph_rule_verdict(g, tangostd_moderate_is_verified_user, NULL), v);
    toulmin_rule *spam = toulmin_rule_with(toulmin_rule_with(toulmin_graph_counter_verdict(g, tangostd_moderate_contains_spam, NULL), body), &cb.base);
    toulmin_rule *trusted = toulmin_rule_with(toulmin_rule_with(toulmin_graph_except_verdict(g, tangostd_moderate_is_trusted_user, NULL), score), &ts.base);
    toulmin_rule_attacks(spam, verified);
    toulmin_rule_attacks(trusted, spam);
    tangostd_moderate_content c = {.body = "looks like spam"};
    tangostd_moderate_author a = {.verified = true, .trust_score = 0.95};
    tangostd_moderate_channel ch = {0};
    tangostd_moderate_content_context cc = {&a, &ch, NULL};
    const char *act = review(g, &c, &cc, NULL);
    ASSERT_TRUE(act && strcmp(act, TANGOSTD_MODERATE_ACTION_BLOCK) != 0);
    toulmin_graph_destroy(g);
    toulmin_spec_free(v);
    toulmin_spec_free(body);
    toulmin_spec_free(score);
}

static toulmin_status always(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, void *ud, bool *act, void **ev) {
    (void)ctx; (void)specs; (void)n; (void)ud;
    *act = true;
    *ev = NULL;
    return TOULMIN_OK;
}
static toulmin_status always_b(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, void *ud, bool *act, void **ev) {
    return always(ctx, specs, n, ud, act, ev);
}

/* TestReview_Branches */
static void test_review_branches(void) {
    tangostd_moderate_content c = {.body = "hello"};
    tangostd_moderate_author a0 = {0};
    tangostd_moderate_channel ch0 = {0};
    tangostd_moderate_content_context cc0 = {&a0, &ch0, NULL};

    /* Error: 순환 공격 */
    toulmin_graph *g = new_graph("test:cycle");
    toulmin_rule *ra = toulmin_graph_rule(g, always, NULL);
    toulmin_rule *rb = toulmin_graph_counter(g, always_b, NULL);
    toulmin_rule_attacks(rb, ra);
    toulmin_rule_attacks(ra, rb);
    tangostd_moderate_moderator *m = tangostd_moderate_new_moderator(g);
    tangostd_moderate_review_result *r = (void *)1;
    toulmin_error *e = tangostd_moderate_moderator_review(m, &c, &cc0, &r);
    ASSERT_NOT_NULL(e);
    ASSERT_NULL(r);
    toulmin_error_free(e);
    tangostd_moderate_moderator_free(m);
    toulmin_graph_destroy(g);

    /* EmptyGraph */
    g = new_graph("test:empty");
    ASSERT_STR_EQ(review(g, &c, &cc0, &r), TANGOSTD_MODERATE_ACTION_BLOCK);
    ASSERT_TRUE(r && !r->allowed && r->verdict == -1);
    tangostd_moderate_review_result_free(r);
    toulmin_graph_destroy(g);

    /* Flag: qualifier 0.6 */
    g = new_graph("test:flag");
    toulmin_spec *v = in_path2("verified", "author", "Verified");
    toulmin_rule_qualifier(toulmin_rule_with(toulmin_graph_rule_verdict(g, tangostd_moderate_is_verified_user, NULL), v), 0.6);
    tangostd_moderate_author a = {.verified = true};
    tangostd_moderate_channel ch = {.type = "general"};
    tangostd_moderate_content_context cc = {&a, &ch, NULL};
    ASSERT_STR_EQ(review(g, &c, &cc, &r), TANGOSTD_MODERATE_ACTION_FLAG);
    ASSERT_TRUE(r && !r->allowed);
    tangostd_moderate_review_result_free(r);
    toulmin_graph_destroy(g);
    toulmin_spec_free(v);
}

void run_tests(void) {
    test_funcs();
    test_arg_num();
    test_classify();
    test_spec_of();
    test_specs();
    test_build_context();
    test_is_verified_user();
    test_is_adult_channel();
    test_is_news_context();
    test_is_educational();
    test_is_trusted_user();
    test_has_min_posts();
    test_contains_hate_speech();
    test_contains_spam();
    test_contains_nsfw();
    test_review_allow();
    test_review_block_and_news();
    test_review_spam_trusted_defeat();
    test_review_branches();
}
