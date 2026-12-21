#define _POSIX_C_SOURCE 200809L
#include <tangstd/moderate.h>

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

static tangine_context *new_ctx(void) {
    tangine_context *ctx = tangine_map_context_create();
    tangine_map_context_set_value_destructor(ctx, tangine_value_release);
    return ctx;
}
static tangine_spec *in_val(const char *name, tangine_value *v) { return tangine_in_spec_value(name, v); }
static tangine_spec *in_path2(const char *name, const char *a, const char *b) {
    const char *p[2] = {a, b};
    return tangine_in_spec_path(name, p, b ? 2 : 1);
}
static tangine_value *classifier_value(tangstd_moderate_classifier *c) {
    return tangine_value_ptr(TANGSTD_MODERATE_CLASSIFIER_TYPE, c, NULL);
}

typedef tangine_status (*rule_fn)(tangine_context *, tangine_spec *const *, size_t, void *, double *, void **);

/* 규칙을 부르고 verdict를 돌려준다. *has_ev에 근거 유무, *ev_num에 FLOAT 근거(없으면 NAN). */
static double call(rule_fn f, tangine_context *ctx, tangine_spec **s, size_t n, bool *has_ev, double *ev_num) {
    double v = 0;
    void *ev = NULL;
    TANGSTD_CHECK(f(ctx, s, n, NULL, &v, &ev) == TANGINE_OK, "rule returns OK");
    if (has_ev) *has_ev = ev != NULL;
    if (ev_num) *ev_num = tangine_value_kind_of(ev) == TANGINE_VALUE_FLOAT ? tangine_value_as_float(ev) : NAN;
    tangine_value_release(ev);
    return v;
}

/* specs를 해제한다(typed spec은 tangine_spec_free가 건너뛴다) */
static void free_specs(tangine_spec **s, size_t n) {
    for (size_t i = 0; i < n; i++) tangine_spec_free(s[i]);
}

/* author·channel만 담은 Context(맵 표현) */
static tangine_context *ctx_with(const tangstd_moderate_author *a, const tangstd_moderate_channel *c) {
    tangstd_moderate_content_context cc = {a, c, NULL};
    return tangstd__moderate_build_context(NULL, &cc);
}
static tangine_context *ctx_set(const char *key, tangine_value *v) {
    tangine_context *ctx = new_ctx();
    ctx->set(ctx, key, v);
    return ctx;
}

/* TestFuncs */
static void test_funcs(void) {
    tangine_error *e = tangine_registry_check(&tangstd_moderate_funcs, "src/moderate");
    if (e) fprintf(stderr, "%s\n", tangine_error_message(e));
    ASSERT_NULL(e);
    tangine_error_free(e);
}

/* TestArgNum */
static void test_arg_num(void) {
    tangine_context *ctx = new_ctx();
    struct { tangine_value *v; bool ok; double want; const char *msg; } cases[] = {
        {tangine_value_float(0.25), true, 0.25, NULL},
        {tangine_value_int(3), true, 3, NULL},
        {tangine_value_int(7), true, 7, NULL},
        {tangine_value_string("x"), false, 0, "moderate: input \"n\": want a number, got string"},
        {tangine_value_float(NAN), false, 0, "moderate: input \"n\": NaN is not a finite number"},
        {tangine_value_float(-INFINITY), false, 0, "moderate: input \"n\": -Inf is not a finite number"},
        {tangine_value_nil(), false, 0, "moderate: input \"n\": want a number, got <nil>"},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        tangine_spec *s[1] = {in_val("n", cases[i].v)};
        double got = -99;
        tangine_error *e = tangstd__moderate_arg_num(ctx, s, 1, "n", &got);
        if (cases[i].ok) ASSERT_TRUE(!e && got == cases[i].want);
        else ASSERT_STR_EQ(tangine_error_message(e), cases[i].msg);
        tangine_error_free(e);
        free_specs(s, 1);
    }
    double got;
    tangine_error *e = tangstd__moderate_arg_num(ctx, NULL, 0, "n", &got);
    ASSERT_STR_EQ(tangine_error_message(e), "moderate: missing input \"n\"");
    tangine_error_free(e);
    tangine_map_context_destroy(ctx);
}

/* TestClassify */
static void test_classify(void) {
    tangine_context *ctx = new_ctx();
    mock_classifier mock = {"spam", 0.9};
    tangstd_moderate_classifier mc = {mock_predict, &mock};
    tangstd_moderate_classifier_spec cs, empty;
    tangstd_moderate_classifier_spec_init(&cs, &mc);
    tangstd_moderate_classifier_spec_init(&empty, NULL);
    tangine_spec *body = in_val("body", tangine_value_string("buy now"));
    tangine_spec *cin = in_val("classifier", classifier_value(&mc));
    tangine_spec *cnil = in_val("classifier", tangine_value_nil());
    double got = -1;

    tangine_spec *s1[2] = {body, &cs.base};
    tangine_error *e = tangstd__moderate_classify(ctx, s1, 2, "spam", &got);
    ASSERT_TRUE(!e && got == 0.9);
    tangine_error_free(e);
    tangine_spec *s2[2] = {cin, body};
    e = tangstd__moderate_classify(ctx, s2, 2, "nsfw", &got);
    ASSERT_TRUE(!e && got == 0);
    tangine_error_free(e);

    tangine_spec *s3[1] = {body};
    tangine_spec *s4[2] = {body, cnil};
    tangine_spec *s5[2] = {body, &empty.base};
    tangine_spec *s6[1] = {&cs.base};
    struct { tangine_spec **s; size_t n; } bad[] = {{s3, 1}, {s4, 2}, {s5, 2}, {s6, 1}};
    for (size_t i = 0; i < 4; i++) {
        e = tangstd__moderate_classify(ctx, bad[i].s, bad[i].n, "spam", &got);
        ASSERT_NOT_NULL(e);
        tangine_error_free(e);
    }
    e = tangstd__moderate_classify(ctx, s5, 2, "spam", &got);
    ASSERT_STR_EQ(tangine_error_message(e), "moderate: classifier is nil");
    tangine_error_free(e);
    tangine_spec_free(body);
    tangine_spec_free(cin);
    tangine_spec_free(cnil);
    tangine_map_context_destroy(ctx);
}

/* TestSpecOf */
static void test_spec_of(void) {
    tangstd_moderate_trust_score_spec ts;
    tangstd_moderate_trust_score_spec_init(&ts, 0.9);
    tangine_spec *in = in_val("trust-score", tangine_value_float(0.5));
    tangine_spec *s[2] = {in, &ts.base};
    ASSERT_PTR_EQ(tangstd__moderate_trust_score_spec_of(s, 2), &ts);
    ASSERT_NULL(tangstd__moderate_min_posts_spec_of(s, 2));
    ASSERT_NULL(tangstd__moderate_trust_score_spec_of(NULL, 0));
    tangine_spec_free(in);
}

/* TestClassifierSpec_SpecName, TestTrustScoreSpec_SpecName, TestMinPostsSpec_SpecName
   TestClassifierSpec_Validate, TestTrustScoreSpec_Validate, TestMinPostsSpec_Validate */
static void test_specs(void) {
    mock_classifier mock = {NULL, 0};
    tangstd_moderate_classifier mc = {mock_predict, &mock};
    tangstd_moderate_classifier_spec c0, c1;
    tangstd_moderate_classifier_spec_init(&c0, NULL);
    tangstd_moderate_classifier_spec_init(&c1, &mc);
    ASSERT_STR_EQ(tangstd_moderate_classifier_spec_spec_name(&c1), "ClassifierSpec");
    tangine_error *e = tangstd_moderate_classifier_spec_validate(&c0);
    ASSERT_STR_EQ(tangine_error_message(e), "ClassifierSpec: Classifier must not be nil");
    tangine_error_free(e);
    ASSERT_NULL(tangstd_moderate_classifier_spec_validate(&c1));
    ASSERT_STR_EQ(c1.base.id(&c1.base), "ClassifierSpec{\"Classifier\":{}}");

    tangstd_moderate_trust_score_spec t;
    tangstd_moderate_trust_score_spec_init(&t, 0.5);
    ASSERT_STR_EQ(tangstd_moderate_trust_score_spec_spec_name(&t), "TrustScoreSpec");
    ASSERT_NULL(tangstd_moderate_trust_score_spec_validate(&t));
    ASSERT_STR_EQ(t.base.id(&t.base), "TrustScoreSpec{\"MinScore\":0.5}");
    t.min_score = -0.1;
    e = tangstd_moderate_trust_score_spec_validate(&t);
    ASSERT_STR_EQ(tangine_error_message(e), "TrustScoreSpec: MinScore must be between 0 and 1, got -0.100000");
    tangine_error_free(e);
    t.min_score = 1.1;
    e = tangstd_moderate_trust_score_spec_validate(&t);
    ASSERT_NOT_NULL(e);
    tangine_error_free(e);

    tangstd_moderate_min_posts_spec m;
    tangstd_moderate_min_posts_spec_init(&m, 10);
    ASSERT_STR_EQ(tangstd_moderate_min_posts_spec_spec_name(&m), "MinPostsSpec");
    ASSERT_STR_EQ(m.base.id(&m.base), "MinPostsSpec{\"MinPosts\":10}");
    m.min_posts = 5;
    ASSERT_NULL(tangstd_moderate_min_posts_spec_validate(&m));
    m.min_posts = -1;
    e = tangstd_moderate_min_posts_spec_validate(&m);
    ASSERT_STR_EQ(tangine_error_message(e), "MinPostsSpec: MinPosts must be non-negative, got -1");
    tangine_error_free(e);
}

/* TestBuildModerateContext */
static void test_build_context(void) {
    const char *media[1] = {"http://example.com/a.png"};
    tangine_value *cm = tangine_value_map();
    tangine_value_map_set(cm, "lang", tangine_value_string("en"));
    tangine_value *mm = tangine_value_map();
    tangine_value_map_set(mm, "source", tangine_value_string("web"));
    tangstd_moderate_content content = {"hello world", media, 1, "text", cm};
    tangstd_moderate_author a = {"u1", true, 5, 0.8};
    tangstd_moderate_channel ch = {"c1", "public", false};
    tangstd_moderate_content_context cc = {&a, &ch, mm};
    tangine_context *ctx = tangstd__moderate_build_context(&content, &cc);
    ASSERT_NOT_NULL(ctx);
    ASSERT_STR_EQ(tangine_value_as_string(ctx->get(ctx, "body"), NULL), "hello world");
    tangine_value *mu = ctx->get(ctx, "mediaURLs");
    ASSERT_TRUE(mu && tangine_value_len(mu) == 1 &&
                strcmp(tangine_value_as_string(tangine_value_list_at(mu, 0), NULL), media[0]) == 0);
    ASSERT_STR_EQ(tangine_value_as_string(ctx->get(ctx, "contentType"), NULL), "text");
    ASSERT_PTR_EQ(ctx->get(ctx, "contentMetadata"), cm);
    ASSERT_PTR_EQ(ctx->get(ctx, "metadata"), mm);
    /* Go는 같은 *Author·*Channel 포인터를 담는다. C는 필드 맵이므로 필드 값을 맞춘다. */
    tangine_value *av = ctx->get(ctx, "author"), *x = NULL;
    ASSERT_TRUE(tangine_value_map_get(av, "ID", &x) && strcmp(tangine_value_as_string(x, NULL), "u1") == 0);
    ASSERT_TRUE(tangine_value_map_get(av, "Verified", &x) && tangine_value_as_bool(x));
    ASSERT_TRUE(tangine_value_map_get(av, "PostCount", &x) && tangine_value_as_int(x) == 5);
    ASSERT_TRUE(tangine_value_map_get(av, "TrustScore", &x) && tangine_value_as_float(x) == 0.8);
    tangine_value *cv = ctx->get(ctx, "channel");
    ASSERT_TRUE(tangine_value_map_get(cv, "ID", &x) && strcmp(tangine_value_as_string(x, NULL), "c1") == 0);
    ASSERT_TRUE(tangine_value_map_get(cv, "Type", &x) && strcmp(tangine_value_as_string(x, NULL), "public") == 0);
    ASSERT_TRUE(tangine_value_map_get(cv, "AgeGated", &x) && !tangine_value_as_bool(x));
    tangine_map_context_destroy(ctx);

    /* nil author·channel·metadata도 키는 있다 */
    ctx = tangstd__moderate_build_context(NULL, NULL);
    ASSERT_TRUE(ctx && ctx->get(ctx, "author") && tangine_value_is_nil(ctx->get(ctx, "author")));
    ASSERT_TRUE(ctx && tangine_value_len(ctx->get(ctx, "mediaURLs")) == 0);
    tangine_map_context_destroy(ctx);
    tangine_value_release(cm);
    tangine_value_release(mm);
}

/* TestIsVerifiedUser, TestIsVerifiedUserRule, TestIsVerifiedUser_NonAuthor */
static void test_is_verified_user(void) {
    tangine_spec *path = in_path2("verified", "author", "Verified");
    for (int i = 0; i < 2; i++) {
        tangstd_moderate_author a = {NULL, i == 0, 0, 0};
        tangine_context *ctx = ctx_with(&a, NULL);
        ASSERT_TRUE(call(tangstd_moderate_is_verified_user, ctx, &path, 1, NULL, NULL) == (i == 0 ? 1 : -1));
        tangine_map_context_destroy(ctx);
    }
    tangine_context *ctx = new_ctx();
    bool ev;
    tangine_spec *t = in_val("verified", tangine_value_bool(true));
    tangine_spec *f = in_val("verified", tangine_value_bool(false));
    tangine_spec *y = in_val("verified", tangine_value_string("yes"));
    ASSERT_TRUE(call(tangstd_moderate_is_verified_user, ctx, &t, 1, &ev, NULL) == 1 && !ev);
    ASSERT_TRUE(call(tangstd_moderate_is_verified_user, ctx, &f, 1, &ev, NULL) == -1 && !ev);
    ASSERT_TRUE(call(tangstd_moderate_is_verified_user, ctx, NULL, 0, &ev, NULL) == -1 && !ev);
    ASSERT_TRUE(call(tangstd_moderate_is_verified_user, ctx, &y, 1, &ev, NULL) == -1 && ev);
    tangine_map_context_destroy(ctx);
    ctx = ctx_set("author", tangine_value_string("not-an-author"));
    ASSERT_TRUE(call(tangstd_moderate_is_verified_user, ctx, &path, 1, NULL, NULL) == -1);
    tangine_map_context_destroy(ctx);
    tangine_spec_free(t);
    tangine_spec_free(f);
    tangine_spec_free(y);
    tangine_spec_free(path);
}

/* TestIsAdultChannel, TestIsAdultChannelRule, TestIsAdultChannel_NonChannel */
static void test_is_adult_channel(void) {
    tangine_spec *path = in_path2("age-gated", "channel", "AgeGated");
    for (int i = 0; i < 2; i++) {
        tangstd_moderate_channel c = {NULL, NULL, i == 0};
        tangine_context *ctx = ctx_with(NULL, &c);
        ASSERT_TRUE(call(tangstd_moderate_is_adult_channel, ctx, &path, 1, NULL, NULL) == (i == 0 ? 1 : -1));
        tangine_map_context_destroy(ctx);
    }
    tangine_context *ctx = new_ctx();
    bool ev;
    tangine_spec *t = in_val("age-gated", tangine_value_bool(true));
    tangine_spec *f = in_val("age-gated", tangine_value_bool(false));
    tangine_spec *y = in_val("age-gated", tangine_value_string("yes"));
    ASSERT_TRUE(call(tangstd_moderate_is_adult_channel, ctx, &t, 1, &ev, NULL) == 1 && !ev);
    ASSERT_TRUE(call(tangstd_moderate_is_adult_channel, ctx, &f, 1, &ev, NULL) == -1 && !ev);
    ASSERT_TRUE(call(tangstd_moderate_is_adult_channel, ctx, NULL, 0, &ev, NULL) == -1 && !ev);
    ASSERT_TRUE(call(tangstd_moderate_is_adult_channel, ctx, &y, 1, &ev, NULL) == -1 && ev);
    tangine_map_context_destroy(ctx);
    ctx = ctx_set("channel", tangine_value_string("not-a-channel"));
    ASSERT_TRUE(call(tangstd_moderate_is_adult_channel, ctx, &path, 1, NULL, NULL) == -1);
    tangine_map_context_destroy(ctx);
    tangine_spec_free(t);
    tangine_spec_free(f);
    tangine_spec_free(y);
    tangine_spec_free(path);
}

/* TestIsNewsContext·TestIsNewsContextRule·TestIsNewsContext_NonChannel,
   TestIsEducational·TestIsEducationalRule·TestIsEducational_Branches */
static void channel_rule_cases(rule_fn f, const char *want) {
    tangine_spec *path = in_path2("channel-type", "channel", "Type");
    const char *types[2] = {want, "general"};
    for (int i = 0; i < 2; i++) {
        tangstd_moderate_channel c = {NULL, types[i], false};
        tangine_context *ctx = ctx_with(NULL, &c);
        ASSERT_TRUE(call(f, ctx, &path, 1, NULL, NULL) == (i == 0 ? 1 : -1));
        tangine_map_context_destroy(ctx);
    }
    tangine_context *ctx = new_ctx();
    bool ev;
    tangine_spec *m = in_val("channel-type", tangine_value_string(want));
    tangine_spec *g = in_val("channel-type", tangine_value_string("general"));
    tangine_spec *n = in_val("channel-type", tangine_value_int(1));
    ASSERT_TRUE(call(f, ctx, &m, 1, &ev, NULL) == 1 && !ev);
    ASSERT_TRUE(call(f, ctx, &g, 1, &ev, NULL) == -1 && !ev);
    ASSERT_TRUE(call(f, ctx, NULL, 0, &ev, NULL) == -1 && ev);
    ASSERT_TRUE(call(f, ctx, &n, 1, &ev, NULL) == -1 && ev);
    tangine_map_context_destroy(ctx);
    ctx = ctx_set("channel", tangine_value_string("not-a-channel"));
    ASSERT_TRUE(call(f, ctx, &path, 1, NULL, NULL) == -1);
    tangine_map_context_destroy(ctx);
    tangine_spec_free(m);
    tangine_spec_free(g);
    tangine_spec_free(n);
    tangine_spec_free(path);
}
static void test_is_news_context(void) { channel_rule_cases(tangstd_moderate_is_news_context, "news"); }
static void test_is_educational(void) { channel_rule_cases(tangstd_moderate_is_educational, "education"); }

/* TestIsTrustedUser, TestIsTrustedUserRule, TestIsTrustedUser_Branches, TestNonFinite */
static void test_is_trusted_user(void) {
    tangine_spec *path = in_path2("trust-score", "author", "TrustScore");
    struct { double score, min, want; } tbl[] = {{0.95, 0.9, 1}, {0.5, 0.9, -1}, {0.9, 0.9, 1}};
    for (size_t i = 0; i < 3; i++) {
        tangstd_moderate_author a = {NULL, false, 0, tbl[i].score};
        tangstd_moderate_trust_score_spec ts;
        tangstd_moderate_trust_score_spec_init(&ts, tbl[i].min);
        tangine_context *ctx = ctx_with(&a, NULL);
        tangine_spec *s[2] = {path, &ts.base};
        ASSERT_TRUE(call(tangstd_moderate_is_trusted_user, ctx, s, 2, NULL, NULL) == tbl[i].want);
        tangine_map_context_destroy(ctx);
    }

    tangine_context *ctx = new_ctx();
    bool ev;
    tangstd_moderate_trust_score_spec ts;
    tangstd_moderate_trust_score_spec_init(&ts, 0.9);
    tangine_spec *s09 = in_val("trust-score", tangine_value_float(0.9));
    tangine_spec *s05 = in_val("trust-score", tangine_value_float(0.5));
    tangine_spec *s095 = in_val("trust-score", tangine_value_float(0.95));
    tangine_spec *s0 = in_val("trust-score", tangine_value_int(0));
    tangine_spec *shigh = in_val("trust-score", tangine_value_string("high"));
    tangine_spec *sinf = in_val("trust-score", tangine_value_float(INFINITY));
    tangine_spec *m01 = in_val("min-score", tangine_value_float(0.1));
    tangine_spec *m09 = in_val("min-score", tangine_value_float(0.9));
    tangine_spec *m1 = in_val("min-score", tangine_value_int(1));
    tangine_spec *m05 = in_val("min-score", tangine_value_float(0.5));
    tangine_spec *a[2] = {s09, &ts.base}, *b[3] = {&ts.base, s05, m01}, *c[2] = {s095, m09}, *d[2] = {s0, m1};
    tangine_spec *e1[1] = {s095}, *f[2] = {shigh, &ts.base}, *g[2] = {sinf, m05}, *h[2] = {s09, m05};
    ASSERT_TRUE(call(tangstd_moderate_is_trusted_user, ctx, a, 2, &ev, NULL) == 1 && !ev);
    ASSERT_TRUE(call(tangstd_moderate_is_trusted_user, ctx, b, 3, &ev, NULL) == -1 && !ev);
    ASSERT_TRUE(call(tangstd_moderate_is_trusted_user, ctx, c, 2, &ev, NULL) == 1 && !ev);
    ASSERT_TRUE(call(tangstd_moderate_is_trusted_user, ctx, d, 2, &ev, NULL) == -1 && !ev);
    ASSERT_TRUE(call(tangstd_moderate_is_trusted_user, ctx, e1, 1, &ev, NULL) == -1 && ev);
    ASSERT_TRUE(call(tangstd_moderate_is_trusted_user, ctx, f, 2, &ev, NULL) == -1 && ev);
    ASSERT_TRUE(call(tangstd_moderate_is_trusted_user, ctx, g, 2, &ev, NULL) == -1 && ev);
    ASSERT_TRUE(call(tangstd_moderate_is_trusted_user, ctx, h, 2, &ev, NULL) == 1);
    tangine_map_context_destroy(ctx);
    tangine_spec *all[] = {s09, s05, s095, s0, shigh, sinf, m01, m09, m1, m05};
    free_specs(all, sizeof all / sizeof all[0]);

    /* NoCriterion, NonAuthor */
    tangstd_moderate_author au = {NULL, false, 0, 0.95};
    ctx = ctx_with(&au, NULL);
    ASSERT_TRUE(call(tangstd_moderate_is_trusted_user, ctx, &path, 1, &ev, NULL) == -1 && ev);
    tangine_map_context_destroy(ctx);
    ctx = ctx_set("author", tangine_value_string("not-an-author"));
    tangine_spec *pn[2] = {path, &ts.base};
    ASSERT_TRUE(call(tangstd_moderate_is_trusted_user, ctx, pn, 2, &ev, NULL) == -1 && ev);
    tangine_map_context_destroy(ctx);
    tangine_spec_free(path);
}

/* TestHasMinPosts, TestHasMinPostsRule, TestHasMinPosts_Branches */
static void test_has_min_posts(void) {
    tangine_spec *path = in_path2("post-count", "author", "PostCount");
    struct { int64_t count, min; double want; } tbl[] = {{100, 10, 1}, {5, 10, -1}};
    for (size_t i = 0; i < 2; i++) {
        tangstd_moderate_author a = {NULL, false, tbl[i].count, 0};
        tangstd_moderate_min_posts_spec mp;
        tangstd_moderate_min_posts_spec_init(&mp, tbl[i].min);
        tangine_context *ctx = ctx_with(&a, NULL);
        tangine_spec *s[2] = {path, &mp.base};
        ASSERT_TRUE(call(tangstd_moderate_has_min_posts, ctx, s, 2, NULL, NULL) == tbl[i].want);
        tangine_map_context_destroy(ctx);
    }

    tangine_context *ctx = new_ctx();
    bool ev;
    tangstd_moderate_min_posts_spec mp;
    tangstd_moderate_min_posts_spec_init(&mp, 10);
    tangine_spec *c10 = in_val("post-count", tangine_value_int(10));
    tangine_spec *c5 = in_val("post-count", tangine_value_int(5));
    tangine_spec *c100 = in_val("post-count", tangine_value_int(100));
    tangine_spec *cmany = in_val("post-count", tangine_value_string("many"));
    tangine_spec *m1 = in_val("min-posts", tangine_value_int(1));
    tangine_spec *m10 = in_val("min-posts", tangine_value_int(10));
    tangine_spec *a[2] = {c10, &mp.base}, *b[3] = {&mp.base, c5, m1}, *c[2] = {c100, m10}, *d[1] = {c100},
                 *e[2] = {cmany, &mp.base};
    ASSERT_TRUE(call(tangstd_moderate_has_min_posts, ctx, a, 2, &ev, NULL) == 1 && !ev);
    ASSERT_TRUE(call(tangstd_moderate_has_min_posts, ctx, b, 3, &ev, NULL) == -1 && !ev);
    ASSERT_TRUE(call(tangstd_moderate_has_min_posts, ctx, c, 2, &ev, NULL) == 1 && !ev);
    ASSERT_TRUE(call(tangstd_moderate_has_min_posts, ctx, d, 1, &ev, NULL) == -1 && ev);
    ASSERT_TRUE(call(tangstd_moderate_has_min_posts, ctx, e, 2, &ev, NULL) == -1 && ev);
    tangine_map_context_destroy(ctx);
    tangine_spec *all[] = {c10, c5, c100, cmany, m1, m10};
    free_specs(all, sizeof all / sizeof all[0]);

    tangstd_moderate_author au = {NULL, false, 100, 0};
    ctx = ctx_with(&au, NULL);
    ASSERT_TRUE(call(tangstd_moderate_has_min_posts, ctx, &path, 1, &ev, NULL) == -1 && ev);
    tangine_map_context_destroy(ctx);
    ctx = ctx_set("author", tangine_value_string("not-an-author"));
    tangine_spec *pn[2] = {path, &mp.base};
    ASSERT_TRUE(call(tangstd_moderate_has_min_posts, ctx, pn, 2, &ev, NULL) == -1 && ev);
    tangine_map_context_destroy(ctx);
    tangine_spec_free(path);
}

/* TestContainsX, TestContainsXRule, TestContainsX_Branches (X = HateSpeech, Spam, NSFW) */
static void classify_rule_cases(rule_fn f, const char *cat, double threshold, double high) {
    mock_classifier mock = {cat, high};
    tangstd_moderate_classifier mc = {mock_predict, &mock};
    tangstd_moderate_classifier_spec cs;
    tangstd_moderate_classifier_spec_init(&cs, &mc);
    tangine_spec *body_path = in_path2("body", "body", NULL);
    tangine_spec *category = in_val("category", tangine_value_string(cat));
    tangine_spec *limit = in_val("threshold", tangine_value_float(threshold));
    bool ev;
    double num;

    /* TestContainsX: body는 ctx 경로, classifier는 ClassifierSpec */
    tangine_context *ctx = ctx_set("body", tangine_value_string("test"));
    tangine_spec *s[4] = {category, limit, body_path, &cs.base};
    ASSERT_TRUE(call(f, ctx, s, 4, NULL, NULL) == 1);
    /* NoClassifier */
    ASSERT_TRUE(call(f, ctx, &body_path, 1, &ev, NULL) == -1 && ev);
    /* BelowThreshold */
    mock.score = 0.2;
    ASSERT_TRUE(call(f, ctx, s, 4, NULL, NULL) == -1);
    tangine_map_context_destroy(ctx);
    /* NonStringBody */
    mock.score = high;
    ctx = ctx_set("body", tangine_value_int(123));
    ASSERT_TRUE(call(f, ctx, s, 4, &ev, NULL) == -1 && ev);
    tangine_map_context_destroy(ctx);

    /* Rule: 기준을 넘으면 1, 기준과 같으면 -1, 근거는 점수 */
    ctx = new_ctx();
    tangine_spec *body = in_val("body", tangine_value_string("text"));
    tangine_spec *cin = in_val("classifier", classifier_value(&mc));
    mock.score = threshold + 0.01;
    tangine_spec *r1[4] = {category, limit, body, &cs.base};
    ASSERT_TRUE(call(f, ctx, r1, 4, NULL, &num) == 1 && num == threshold + 0.01);
    mock.score = threshold;
    tangine_spec *r2[4] = {category, limit, cin, body};
    ASSERT_TRUE(call(f, ctx, r2, 4, NULL, &num) == -1 && num == threshold);
    ASSERT_TRUE(call(f, ctx, &body, 1, &ev, NULL) == -1 && ev);
    tangine_map_context_destroy(ctx);
    tangine_spec_free(body);
    tangine_spec_free(cin);
    tangine_spec_free(body_path);
    tangine_spec_free(category);
    tangine_spec_free(limit);
}
static void test_contains_hate_speech(void) { classify_rule_cases(tangstd_moderate_classification_exceeds, "hate_speech", 0.8, 0.95); }
static void test_contains_spam(void) { classify_rule_cases(tangstd_moderate_classification_exceeds, "spam", 0.7, 0.9); }
static void test_contains_nsfw(void) { classify_rule_cases(tangstd_moderate_classification_exceeds, "nsfw", 0.8, 0.95); }

/* --- Review --- */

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
}
