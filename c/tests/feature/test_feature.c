#define _POSIX_C_SOURCE 200809L
#include <tangstd/feature.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "../../src/feature/feature_internal.h"
#include "test.h"

/* --- 도우미 --- */

static tangine_context *new_ctx(void) {
    tangine_context *ctx = tangine_map_context_create();
    tangine_map_context_set_value_destructor(ctx, tangine_value_release);
    return ctx;
}

static tangine_spec *in_val(const char *name, tangine_value *v) { return tangine_in_spec_value(name, v); }
static tangine_spec *in_path1(const char *name, const char *a) {
    const char *p[1] = {a};
    return tangine_in_spec_path(name, p, 1);
}
static tangine_spec *in_path2(const char *name, const char *a, const char *b) {
    const char *p[2] = {a, b};
    return tangine_in_spec_path(name, p, 2);
}
static void free_specs(tangine_spec **s, size_t n) {
    for (size_t i = 0; i < n; i++) tangine_spec_free(s[i]);
}

/* 규칙을 부르고 근거가 있었는지 *has_ev에 적은 뒤 근거를 놓는다. */
static double call(tangine_verdict_func fn, tangine_context *ctx, tangine_spec *const *specs, size_t n, bool *has_ev) {
    double v = 0;
    void *ev = NULL;
    tangine_status st = fn(ctx, specs, n, NULL, &v, &ev);
    if (st != TANGINE_OK) v = 99;
    if (has_ev) *has_ev = ev != NULL;
    tangine_value_release(ev);
    return v;
}

/* map[string]any{k: v} */
static tangine_value *map1(const char *k, tangine_value *v) {
    tangine_value *m = tangine_value_map();
    tangine_value_map_set(m, k, v);
    return m;
}

static void test_funcs(void) {
    tangine_error *e = tangine_registry_check(&tangstd_feature_funcs, "src/feature");
    if (e) fprintf(stderr, "%s\n", tangine_error_message(e));
    ASSERT_NULL(e);
    tangine_error_free(e);
}

/* TestArgNum */
static void test_arg_num(void) {
    tangine_context *ctx = new_ctx();
    double got;
    tangine_spec *s = in_val("n", tangine_value_float(0.25));
    ASSERT_TRUE(tangstd__feature_arg_num(ctx, &s, 1, "n", &got) == NULL && got == 0.25);
    tangine_spec_free(s);
    s = in_val("n", tangine_value_int(3));
    ASSERT_TRUE(tangstd__feature_arg_num(ctx, &s, 1, "n", &got) == NULL && got == 3);
    tangine_spec_free(s);
    /* Go int(7): C 값에는 INT(int64) 하나뿐이다 */
    s = in_val("n", tangine_value_int(7));
    ASSERT_TRUE(tangstd__feature_arg_num(ctx, &s, 1, "n", &got) == NULL && got == 7);
    tangine_spec_free(s);
    tangine_error *e;
    s = in_val("n", tangine_value_string("x"));
    e = tangstd__feature_arg_num(ctx, &s, 1, "n", &got);
    ASSERT_STR_EQ(tangine_error_message(e), "feature: input \"n\": want a number, got string");
    tangine_error_free(e);
    tangine_spec_free(s);
    s = in_val("n", tangine_value_float(NAN));
    e = tangstd__feature_arg_num(ctx, &s, 1, "n", &got);
    ASSERT_STR_EQ(tangine_error_message(e), "feature: input \"n\": NaN is not a finite number");
    tangine_error_free(e);
    tangine_spec_free(s);
    s = in_val("n", tangine_value_float(-INFINITY));
    e = tangstd__feature_arg_num(ctx, &s, 1, "n", &got);
    ASSERT_STR_EQ(tangine_error_message(e), "feature: input \"n\": -Inf is not a finite number");
    tangine_error_free(e);
    tangine_spec_free(s);
    e = tangstd__feature_arg_num(ctx, NULL, 0, "n", &got);
    ASSERT_STR_EQ(tangine_error_message(e), "feature: missing input \"n\"");
    tangine_error_free(e);
    tangine_map_context_destroy(ctx);
}

/* TestNonFinite */
static void test_non_finite(void) {
    tangine_context *ctx = new_ctx();
    bool ev;
    tangine_spec *s[2] = {in_val("user-id", tangine_value_string("u1")), in_val("percentage", tangine_value_float(INFINITY))};
    ASSERT_TRUE(call(tangstd_feature_is_user_in_percentage, ctx, s, 2, &ev) == -1 && ev);
    tangine_spec_free(s[1]);
    s[1] = in_val("percentage", tangine_value_float(1.0));
    ASSERT_TRUE(call(tangstd_feature_is_user_in_percentage, ctx, s, 2, &ev) == 1);
    free_specs(s, 2);
    tangine_map_context_destroy(ctx);
}

/* TestHasAttributeRule */
static void test_has_attribute_rule(void) {
    tangine_context *ctx = new_ctx();
    bool ev;
    tangine_spec *attrs = in_val("attributes", map1("plan", tangine_value_string("pro")));
    tangine_spec *key_plan = in_val("key", tangine_value_string("plan"));
    tangine_spec *key_tier = in_val("key", tangine_value_string("tier"));
    tangine_spec *value = in_val("value", tangine_value_string("pro"));
    tangstd_feature_attribute_spec *pro = tangstd_feature_attribute_spec_new("plan", tangine_value_string("pro"));
    tangstd_feature_attribute_spec *free_ = tangstd_feature_attribute_spec_new("plan", tangine_value_string("free"));

    tangine_spec *s1[2] = {attrs, &pro->base};
    ASSERT_TRUE(call(tangstd_feature_has_attribute, ctx, s1, 2, &ev) == 1 && !ev);
    tangine_spec *s2[2] = {&free_->base, attrs};
    ASSERT_TRUE(call(tangstd_feature_has_attribute, ctx, s2, 2, &ev) == -1 && !ev);
    tangine_spec *s3[3] = {attrs, key_plan, value};
    ASSERT_TRUE(call(tangstd_feature_has_attribute, ctx, s3, 3, &ev) == 1 && !ev);
    tangine_spec *s4[3] = {attrs, key_tier, value};
    ASSERT_TRUE(call(tangstd_feature_has_attribute, ctx, s4, 3, &ev) == -1 && !ev);
    tangine_spec *s5[2] = {attrs, value};
    ASSERT_TRUE(call(tangstd_feature_has_attribute, ctx, s5, 2, &ev) == -1 && ev);
    tangine_spec *s6[2] = {attrs, key_plan};
    ASSERT_TRUE(call(tangstd_feature_has_attribute, ctx, s6, 2, &ev) == -1 && ev);
    tangine_spec *not_map = in_val("attributes", tangine_value_string("not-a-map"));
    tangine_spec *s7[2] = {not_map, &pro->base};
    ASSERT_TRUE(call(tangstd_feature_has_attribute, ctx, s7, 2, &ev) == -1 && ev);

    tangine_spec *all[] = {attrs, key_plan, key_tier, value, not_map};
    free_specs(all, 5);
    tangstd_feature_attribute_spec_free(pro);
    tangstd_feature_attribute_spec_free(free_);
    tangine_map_context_destroy(ctx);
}

/* TestIsBetaUserRule, TestIsInternalStaffRule, TestIsLegacyBrowserRule */
static void bool_rule_cases(tangine_verdict_func fn, const char *name) {
    tangine_context *ctx = new_ctx();
    bool ev;
    tangine_spec *s = in_val(name, tangine_value_bool(true));
    ASSERT_TRUE(call(fn, ctx, &s, 1, &ev) == 1 && !ev);
    tangine_spec_free(s);
    s = in_val(name, tangine_value_bool(false));
    ASSERT_TRUE(call(fn, ctx, &s, 1, &ev) == -1 && !ev);
    tangine_spec_free(s);
    ASSERT_TRUE(call(fn, ctx, NULL, 0, &ev) == -1 && !ev);
    s = in_val(name, tangine_value_string("yes"));
    ASSERT_TRUE(call(fn, ctx, &s, 1, &ev) == -1 && ev);
    tangine_spec_free(s);
    tangine_map_context_destroy(ctx);
}

static void test_bool_rules(void) {
    bool_rule_cases(tangstd_feature_is_beta_user, "beta");
    bool_rule_cases(tangstd_feature_is_internal_staff, "internal");
    bool_rule_cases(tangstd_feature_is_legacy_browser, "legacy-browser");
}

/* TestIsRegionRule */
static void test_is_region_rule(void) {
    tangine_context *ctx = new_ctx();
    bool ev;
    tangstd_feature_region_spec *kr = tangstd_feature_region_spec_new("KR");
    tangine_spec *user_kr = in_val("user-region", tangine_value_string("KR"));
    tangine_spec *user_us = in_val("user-region", tangine_value_string("US"));
    tangine_spec *user_123 = in_val("user-region", tangine_value_int(123));
    tangine_spec *region_kr = in_val("region", tangine_value_string("KR"));
    tangine_spec *region_us = in_val("region", tangine_value_string("US"));

    tangine_spec *s1[2] = {user_kr, &kr->base};
    ASSERT_TRUE(call(tangstd_feature_is_region, ctx, s1, 2, &ev) == 1 && !ev);
    tangine_spec *s2[3] = {&kr->base, user_us, region_us};
    ASSERT_TRUE(call(tangstd_feature_is_region, ctx, s2, 3, &ev) == -1 && !ev);
    tangine_spec *s3[2] = {user_kr, region_kr};
    ASSERT_TRUE(call(tangstd_feature_is_region, ctx, s3, 2, &ev) == 1 && !ev);
    tangine_spec *s4[2] = {user_us, region_kr};
    ASSERT_TRUE(call(tangstd_feature_is_region, ctx, s4, 2, &ev) == -1 && !ev);
    tangine_spec *s5[1] = {user_kr};
    ASSERT_TRUE(call(tangstd_feature_is_region, ctx, s5, 1, &ev) == -1 && ev);
    tangine_spec *s6[2] = {user_123, &kr->base};
    ASSERT_TRUE(call(tangstd_feature_is_region, ctx, s6, 2, &ev) == -1 && ev);

    tangine_spec *all[] = {user_kr, user_us, user_123, region_kr, region_us};
    free_specs(all, 5);
    tangstd_feature_region_spec_free(kr);
    tangine_map_context_destroy(ctx);
}

/* TestIsUserInPercentageRule */
static void test_is_user_in_percentage_rule(void) {
    tangine_context *ctx = new_ctx();
    bool ev;
    double h = tangstd__feature_hash_percentage("user-123");
    tangine_spec *id = in_val("user-id", tangine_value_string("user-123"));
    tangstd_feature_percentage_spec *p100 = tangstd_feature_percentage_spec_new(1.0);
    tangstd_feature_percentage_spec *p0 = tangstd_feature_percentage_spec_new(0);

    tangine_spec *s1[2] = {&p100->base, id};
    ASSERT_TRUE(call(tangstd_feature_is_user_in_percentage, ctx, s1, 2, &ev) == 1 && !ev);
    tangine_spec *s2[2] = {id, &p0->base};
    ASSERT_TRUE(call(tangstd_feature_is_user_in_percentage, ctx, s2, 2, &ev) == -1 && !ev);
    tangine_spec *above = in_val("percentage", tangine_value_float(h + 0.01));
    tangine_spec *s3[2] = {id, above};
    ASSERT_TRUE(call(tangstd_feature_is_user_in_percentage, ctx, s3, 2, &ev) == 1 && !ev);
    tangine_spec *equal = in_val("percentage", tangine_value_float(h));
    tangine_spec *s4[2] = {id, equal};
    ASSERT_TRUE(call(tangstd_feature_is_user_in_percentage, ctx, s4, 2, &ev) == -1 && !ev);
    tangine_spec *one = in_val("percentage", tangine_value_int(1));
    tangine_spec *s5[2] = {id, one};
    ASSERT_TRUE(call(tangstd_feature_is_user_in_percentage, ctx, s5, 2, &ev) == 1 && !ev);
    tangine_spec *s6[1] = {id};
    ASSERT_TRUE(call(tangstd_feature_is_user_in_percentage, ctx, s6, 1, &ev) == -1 && ev);
    tangine_spec *bad = in_val("user-id", tangine_value_int(123));
    tangine_spec *s7[2] = {bad, &p100->base};
    ASSERT_TRUE(call(tangstd_feature_is_user_in_percentage, ctx, s7, 2, &ev) == -1 && ev);

    tangine_spec *all[] = {id, above, equal, one, bad};
    free_specs(all, 5);
    tangstd_feature_percentage_spec_free(p100);
    tangstd_feature_percentage_spec_free(p0);
    tangine_map_context_destroy(ctx);
}

/* TestSameAttr */
static void test_same_attr(void) {
    tangine_context *ctx = new_ctx();
    tangine_value *attrs = tangine_value_map();
    tangine_value *tags = tangine_value_list();
    tangine_value_list_append(tags, tangine_value_string("a"));
    tangine_value_map_set(attrs, "tags", tags);
    tangine_value_map_set(attrs, "meta", tangine_value_map());
    tangine_value_map_set(attrs, "plan", tangine_value_string("pro"));
    tangine_value_map_set(attrs, "nothing", NULL);
    tangine_value *a_list = tangine_value_list();
    tangine_value_list_append(a_list, tangine_value_string("a"));
    struct { const char *name; const char *key; tangine_value *value; double want; } cases[] = {
        {"slice attribute vs slice", "tags", a_list, -1},
        {"map attribute vs map", "meta", tangine_value_map(), -1},
        {"missing key vs nil", "absent", NULL, -1},
        {"present nil vs nil", "nothing", NULL, 1},
        {"present nil vs string", "nothing", tangine_value_string("x"), -1},
        {"different type", "plan", tangine_value_int(1), -1},
        {"same string", "plan", tangine_value_string("pro"), 1},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        tangine_spec *s[3] = {in_val("attributes", tangine_value_retain(attrs)),
                              in_val("key", tangine_value_string(cases[i].key)), in_val("value", cases[i].value)};
        double got = call(tangstd_feature_has_attribute, ctx, s, 3, NULL);
        if (got != cases[i].want) fprintf(stderr, "%s: got %g, want %g\n", cases[i].name, got, cases[i].want);
        ASSERT_TRUE(got == cases[i].want);
        free_specs(s, 3);
    }
    tangine_value_release(attrs);
    tangine_map_context_destroy(ctx);
}

/* TestSpecOf */
static void test_spec_of(void) {
    tangstd_feature_region_spec *rs = tangstd_feature_region_spec_new("KR");
    tangine_spec *user = in_val("user-region", tangine_value_string("KR"));
    tangine_spec *specs[2] = {user, &rs->base};
    ASSERT_PTR_EQ(tangstd__feature_region_spec_of(specs, 2), rs);
    ASSERT_NULL(tangstd__feature_percentage_spec_of(specs, 2));
    ASSERT_NULL(tangstd__feature_region_spec_of(NULL, 0));
    tangine_spec_free(user);
    tangstd_feature_region_spec_free(rs);
}

/* TestAttributeSpec_SpecName, TestPercentageSpec_SpecName, TestRegionSpec_SpecName */
static void test_spec_names(void) {
    tangstd_feature_attribute_spec *a = tangstd_feature_attribute_spec_new("beta", tangine_value_bool(true));
    tangstd_feature_percentage_spec *p = tangstd_feature_percentage_spec_new(0.5);
    tangstd_feature_region_spec *r = tangstd_feature_region_spec_new("KR");
    ASSERT_STR_EQ(tangstd_feature_attribute_spec_spec_name(a), "AttributeSpec");
    ASSERT_STR_EQ(tangstd_feature_percentage_spec_spec_name(p), "PercentageSpec");
    ASSERT_STR_EQ(tangstd_feature_region_spec_spec_name(r), "RegionSpec");
    ASSERT_STR_EQ(a->base.name(&a->base), "AttributeSpec");
    ASSERT_STR_EQ(p->base.name(&p->base), "PercentageSpec");
    ASSERT_STR_EQ(r->base.name(&r->base), "RegionSpec");
    /* 규칙 ID 정체성: Go ruleID처럼 SpecName + json.Marshal */
    ASSERT_STR_EQ(a->base.id(&a->base), "AttributeSpec{\"Key\":\"beta\",\"Value\":true}");
    ASSERT_STR_EQ(p->base.id(&p->base), "PercentageSpec{\"Percentage\":0.5}");
    ASSERT_STR_EQ(r->base.id(&r->base), "RegionSpec{\"Region\":\"KR\"}");
    tangstd_feature_attribute_spec_free(a);
    tangstd_feature_percentage_spec_free(p);
    tangstd_feature_region_spec_free(r);
}

/* TestAttributeSpec_Validate, TestPercentageSpec_Validate, TestRegionSpec_Validate */
static void test_spec_validate(void) {
    tangstd_feature_attribute_spec *a = tangstd_feature_attribute_spec_new("", tangine_value_bool(true));
    tangine_error *e = tangstd_feature_attribute_spec_validate(a);
    ASSERT_STR_EQ(tangine_error_message(e), "AttributeSpec: Key must not be empty");
    ASSERT_TRUE(a->base.validate(&a->base) == TANGINE_ERR_INVALID_ARG);
    tangine_error_free(e);
    tangstd_feature_attribute_spec_free(a);
    a = tangstd_feature_attribute_spec_new("beta", tangine_value_bool(true));
    ASSERT_NULL(tangstd_feature_attribute_spec_validate(a));
    ASSERT_TRUE(a->base.validate(&a->base) == TANGINE_OK);
    tangstd_feature_attribute_spec_free(a);

    tangstd_feature_percentage_spec *p = tangstd_feature_percentage_spec_new(-0.1);
    e = tangstd_feature_percentage_spec_validate(p);
    ASSERT_STR_EQ(tangine_error_message(e), "PercentageSpec: Percentage must be between 0 and 1, got -0.100000");
    tangine_error_free(e);
    tangstd_feature_percentage_spec_free(p);
    p = tangstd_feature_percentage_spec_new(1.1);
    e = tangstd_feature_percentage_spec_validate(p);
    ASSERT_NOT_NULL(e);
    tangine_error_free(e);
    tangstd_feature_percentage_spec_free(p);
    p = tangstd_feature_percentage_spec_new(0.5);
    ASSERT_NULL(tangstd_feature_percentage_spec_validate(p));
    tangstd_feature_percentage_spec_free(p);

    tangstd_feature_region_spec *r = tangstd_feature_region_spec_new("");
    e = tangstd_feature_region_spec_validate(r);
    ASSERT_STR_EQ(tangine_error_message(e), "RegionSpec: Region must not be empty");
    tangine_error_free(e);
    tangstd_feature_region_spec_free(r);
    r = tangstd_feature_region_spec_new("KR");
    ASSERT_NULL(tangstd_feature_region_spec_validate(r));
    tangstd_feature_region_spec_free(r);
}

/* TestBuildFeatureContext */
static void test_build_feature_context(void) {
    tangine_value *user = tangine_value_string("someUser");
    tangine_value *attrs = map1("beta", tangine_value_bool(true));
    tangstd_feature_user_context uc = {user, "u-1", "KR", attrs};
    tangine_context *ctx = tangstd__feature_build_feature_context("myFeature", &uc);
    tangine_value *v = ctx->get(ctx, "featureName");
    ASSERT_STR_EQ(tangine_value_as_string(v, NULL), "myFeature");
    ASSERT_PTR_EQ(ctx->get(ctx, "user"), user);
    ASSERT_STR_EQ(tangine_value_as_string(ctx->get(ctx, "id"), NULL), "u-1");
    ASSERT_STR_EQ(tangine_value_as_string(ctx->get(ctx, "region"), NULL), "KR");
    ASSERT_NOT_NULL(ctx->get(ctx, "attributes"));
    tangine_map_context_destroy(ctx);
    tangine_value_release(user);
    tangine_value_release(attrs);
}

static void test_has_attribute_branches(void) {
    bool ev;
    tangine_spec *attrs = in_path1("attributes", "attributes");
    { /* NoCriterion */
        tangine_context *ctx = new_ctx();
        ctx->set(ctx, "attributes", map1("plan", tangine_value_string("pro")));
        ASSERT_TRUE(call(tangstd_feature_has_attribute, ctx, &attrs, 1, &ev) == -1 && ev);
        tangine_map_context_destroy(ctx);
    }
    { /* NonMapAttributes */
        tangine_context *ctx = new_ctx();
        ctx->set(ctx, "attributes", tangine_value_string("not-a-map"));
        tangstd_feature_attribute_spec *as = tangstd_feature_attribute_spec_new("plan", tangine_value_string("pro"));
        tangine_spec *s[2] = {attrs, &as->base};
        ASSERT_TRUE(call(tangstd_feature_has_attribute, ctx, s, 2, &ev) == -1 && ev);
        tangstd_feature_attribute_spec_free(as);
        tangine_map_context_destroy(ctx);
    }
    tangine_spec_free(attrs);
}

/* TestHasAttribute */
static void test_has_attribute(void) {
    struct { const char *name; const char *attr_val; double want; } cases[] = {
        {"match", "pro", 1},
        {"mismatch", "free", -1},
        {"missing", NULL, -1},
    };
    tangine_spec *attrs = in_path1("attributes", "attributes");
    for (size_t i = 0; i < 3; i++) {
        tangine_context *ctx = new_ctx();
        tangine_value *m = cases[i].attr_val ? map1("plan", tangine_value_string(cases[i].attr_val)) : tangine_value_map();
        ctx->set(ctx, "attributes", m);
        tangstd_feature_attribute_spec *as = tangstd_feature_attribute_spec_new("plan", tangine_value_string("pro"));
        tangine_spec *s[2] = {attrs, &as->base};
        double got = call(tangstd_feature_has_attribute, ctx, s, 2, NULL);
        if (got != cases[i].want) fprintf(stderr, "%s: got %g\n", cases[i].name, got);
        ASSERT_TRUE(got == cases[i].want);
        tangstd_feature_attribute_spec_free(as);
        tangine_map_context_destroy(ctx);
    }
    tangine_spec_free(attrs);
}

/* TestHashPercentageDeterministic */
static void test_hash_percentage_deterministic(void) {
    ASSERT_TRUE(tangstd__feature_hash_percentage("user-abc") == tangstd__feature_hash_percentage("user-abc"));
    /* FNV-1a 32 기준값: "" → 2166136261, "a" → 0xe40c292c */
    ASSERT_TRUE(tangstd__feature_hash_percentage("") == 2166136261.0 / 4294967296.0);
    ASSERT_TRUE(tangstd__feature_hash_percentage("a") == (double)0xe40c292cu / 4294967296.0);
}

/* TestHashPercentageDistribution */
static void test_hash_percentage_distribution(void) {
    int n = 10000, buckets = 10, counts[10] = {0};
    char id[32];
    for (int i = 0; i < n; i++) {
        snprintf(id, sizeof id, "user-%d", i);
        int b = (int)(tangstd__feature_hash_percentage(id) * buckets);
        if (b >= buckets) b = buckets - 1;
        counts[b]++;
    }
    double expected = (double)n / buckets;
    bool ok = true;
    for (int i = 0; i < buckets; i++)
        if (fabs(counts[i] - expected) / expected > 0.25) ok = false;
    ASSERT_TRUE(ok);
}

/* TestHashPercentageRange */
static void test_hash_percentage_range(void) {
    char id[32];
    bool ok = true;
    for (int i = 0; i < 1000; i++) {
        snprintf(id, sizeof id, "user-%d", i);
        double h = tangstd__feature_hash_percentage(id);
        if (h < 0 || h >= 1) ok = false;
    }
    ASSERT_TRUE(ok);
}

/* TestIsBetaUser_NonMapAttributes, TestIsInternalStaff_NonMapAttributes, TestIsLegacyBrowser_NonMapAttributes */
static void non_map_case(tangine_verdict_func fn, const char *name, const char *attr) {
    bool ev;
    tangine_spec *s = in_path2(name, "attributes", attr);
    tangine_context *ctx = new_ctx();
    ctx->set(ctx, "attributes", tangine_value_string("not-a-map"));
    ASSERT_TRUE(call(fn, ctx, &s, 1, &ev) == -1 && !ev);
    ctx->set(ctx, "attributes", map1(attr, tangine_value_string("yes")));
    ASSERT_TRUE(call(fn, ctx, &s, 1, &ev) == -1 && ev);
    tangine_map_context_destroy(ctx);
    tangine_spec_free(s);
}

static void test_non_map_attributes(void) {
    non_map_case(tangstd_feature_is_beta_user, "beta", "beta");
    non_map_case(tangstd_feature_is_internal_staff, "internal", "internal");
    non_map_case(tangstd_feature_is_legacy_browser, "legacy-browser", "legacy_browser");
}

/* TestIsBetaUser, TestIsInternalStaff, TestIsLegacyBrowser */
static void attr_cases(tangine_verdict_func fn, const char *name, const char *attr) {
    tangine_spec *s = in_path2(name, "attributes", attr);
    struct { int set; double want; } cases[] = {{1, 1}, {0, -1}, {-1, -1}}; /* set, unset, no attr */
    for (int i = 0; i < 3; i++) {
        tangine_context *ctx = new_ctx();
        ctx->set(ctx, "attributes", cases[i].set < 0 ? tangine_value_map() : map1(attr, tangine_value_bool(cases[i].set)));
        ASSERT_TRUE(call(fn, ctx, &s, 1, NULL) == cases[i].want);
        tangine_map_context_destroy(ctx);
    }
    tangine_spec_free(s);
}

static void test_attr_rules(void) {
    attr_cases(tangstd_feature_is_beta_user, "beta", "beta");
    attr_cases(tangstd_feature_is_internal_staff, "internal", "internal");
    attr_cases(tangstd_feature_is_legacy_browser, "legacy-browser", "legacy_browser");
}

/* TestIsRegion_Branches */
static void test_is_region_branches(void) {
    bool ev;
    tangine_spec *user = in_path1("user-region", "region");
    { /* NoCriterion */
        tangine_context *ctx = new_ctx();
        ctx->set(ctx, "region", tangine_value_string("KR"));
        ASSERT_TRUE(call(tangstd_feature_is_region, ctx, &user, 1, &ev) == -1 && ev);
        tangine_map_context_destroy(ctx);
    }
    { /* NonStringRegion */
        tangine_context *ctx = new_ctx();
        ctx->set(ctx, "region", tangine_value_int(123));
        tangstd_feature_region_spec *kr = tangstd_feature_region_spec_new("KR");
        tangine_spec *s[2] = {user, &kr->base};
        ASSERT_TRUE(call(tangstd_feature_is_region, ctx, s, 2, &ev) == -1 && ev);
        tangstd_feature_region_spec_free(kr);
        tangine_map_context_destroy(ctx);
    }
    tangine_spec_free(user);
}

/* TestIsRegion */
static void test_is_region(void) {
    struct { const char *region, *back; double want; } cases[] = {{"KR", "KR", 1}, {"US", "KR", -1}};
    tangine_spec *user = in_path1("user-region", "region");
    for (int i = 0; i < 2; i++) {
        tangine_context *ctx = new_ctx();
        ctx->set(ctx, "region", tangine_value_string(cases[i].region));
        tangstd_feature_region_spec *rs = tangstd_feature_region_spec_new(cases[i].back);
        tangine_spec *s[2] = {user, &rs->base};
        ASSERT_TRUE(call(tangstd_feature_is_region, ctx, s, 2, NULL) == cases[i].want);
        tangstd_feature_region_spec_free(rs);
        tangine_map_context_destroy(ctx);
    }
    tangine_spec_free(user);
}

/* TestIsUserInPercentage_Branches */
static void test_is_user_in_percentage_branches(void) {
    bool ev;
    tangine_spec *id = in_path1("user-id", "id");
    { /* NoCriterion */
        tangine_context *ctx = new_ctx();
        ctx->set(ctx, "id", tangine_value_string("user-123"));
        ASSERT_TRUE(call(tangstd_feature_is_user_in_percentage, ctx, &id, 1, &ev) == -1 && ev);
        tangine_map_context_destroy(ctx);
    }
    { /* NonStringID */
        tangine_context *ctx = new_ctx();
        ctx->set(ctx, "id", tangine_value_int(123));
        tangstd_feature_percentage_spec *p = tangstd_feature_percentage_spec_new(1.0);
        tangine_spec *s[2] = {id, &p->base};
        ASSERT_TRUE(call(tangstd_feature_is_user_in_percentage, ctx, s, 2, &ev) == -1 && ev);
        tangstd_feature_percentage_spec_free(p);
        tangine_map_context_destroy(ctx);
    }
    tangine_spec_free(id);
}

/* TestIsUserInPercentage */
static void test_is_user_in_percentage(void) {
    double h = tangstd__feature_hash_percentage("user-123");
    tangine_context *ctx = new_ctx();
    ctx->set(ctx, "id", tangine_value_string("user-123"));
    tangine_spec *id = in_path1("user-id", "id");
    double pcts[4] = {1.0, 0.0, h + 0.01, h + 0.01};
    double got[4];
    for (int i = 0; i < 4; i++) {
        tangstd_feature_percentage_spec *p = tangstd_feature_percentage_spec_new(pcts[i]);
        tangine_spec *s[2] = {id, &p->base};
        got[i] = call(tangstd_feature_is_user_in_percentage, ctx, s, 2, NULL);
        tangstd_feature_percentage_spec_free(p);
    }
    ASSERT_TRUE(got[0] == 1);
    ASSERT_TRUE(got[1] == -1);
    ASSERT_TRUE(got[2] == got[3]);
    tangine_spec_free(id);
    tangine_map_context_destroy(ctx);
}

void run_tests(void) {
    test_funcs();
    test_arg_num();
    test_non_finite();
    test_has_attribute_rule();
    test_bool_rules();
    test_is_region_rule();
    test_is_user_in_percentage_rule();
    test_same_attr();
    test_spec_of();
    test_spec_names();
    test_spec_validate();
    test_build_feature_context();
    test_has_attribute_branches();
    test_has_attribute();
    test_hash_percentage_deterministic();
    test_hash_percentage_distribution();
    test_hash_percentage_range();
    test_non_map_attributes();
    test_attr_rules();
    test_is_region_branches();
    test_is_region();
    test_is_user_in_percentage_branches();
    test_is_user_in_percentage();
}
