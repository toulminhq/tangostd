#define _POSIX_C_SOURCE 200809L
#include <tangostd/feature.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "../../src/feature/feature_internal.h"
#include "test.h"

/* --- 도우미 --- */

static toulmin_context *new_ctx(void) {
    toulmin_context *ctx = toulmin_map_context_create();
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    return ctx;
}

static toulmin_spec *in_val(const char *name, toulmin_value *v) { return toulmin_in_spec_value(name, v); }
static toulmin_spec *in_path1(const char *name, const char *a) {
    const char *p[1] = {a};
    return toulmin_in_spec_path(name, p, 1);
}
static toulmin_spec *in_path2(const char *name, const char *a, const char *b) {
    const char *p[2] = {a, b};
    return toulmin_in_spec_path(name, p, 2);
}
static void free_specs(toulmin_spec **s, size_t n) {
    for (size_t i = 0; i < n; i++) toulmin_spec_free(s[i]);
}

/* 규칙을 부르고 근거가 있었는지 *has_ev에 적은 뒤 근거를 놓는다. */
static double call(toulmin_verdict_func fn, toulmin_context *ctx, toulmin_spec *const *specs, size_t n, bool *has_ev) {
    double v = 0;
    void *ev = NULL;
    toulmin_status st = fn(ctx, specs, n, NULL, &v, &ev);
    if (st != TOULMIN_OK) v = 99;
    if (has_ev) *has_ev = ev != NULL;
    toulmin_value_release(ev);
    return v;
}

/* map[string]any{k: v} */
static toulmin_value *map1(const char *k, toulmin_value *v) {
    toulmin_value *m = toulmin_value_map();
    toulmin_value_map_set(m, k, v);
    return m;
}

static toulmin_status cycle_a(toulmin_context *c, toulmin_spec *const *s, size_t n, void *u, double *v, void **e) {
    (void)c; (void)s; (void)n; (void)u;
    *v = 1;
    *e = NULL;
    return TOULMIN_OK;
}
static toulmin_status cycle_b(toulmin_context *c, toulmin_spec *const *s, size_t n, void *u, double *v, void **e) {
    (void)c; (void)s; (void)n; (void)u;
    *v = 1;
    *e = NULL;
    return TOULMIN_OK;
}

static toulmin_graph *new_graph(const char *name) {
    toulmin_graph *g = toulmin_graph_create(name);
    toulmin_graph_set_evidence_destructor(g, toulmin_value_release);
    return g;
}

static toulmin_graph *cycle_graph(void) {
    toulmin_graph *g = new_graph("feature:cycle");
    toulmin_rule *a = toulmin_graph_rule_verdict(g, cycle_a, NULL);
    toulmin_rule *b = toulmin_graph_counter_verdict(g, cycle_b, NULL);
    toulmin_rule_attacks(b, a);
    toulmin_rule_attacks(a, b);
    return g;
}

/* g에 IsBetaUser(beta ← attributes.beta) 규칙을 단다. spec은 *out_spec(호출자 해제). */
static toulmin_graph *beta_graph(const char *name, toulmin_spec **out_spec) {
    toulmin_graph *g = new_graph(name);
    *out_spec = in_path2("beta", "attributes", "beta");
    toulmin_rule_with(toulmin_graph_rule_verdict(g, tangostd_feature_is_beta_user, NULL), *out_spec);
    return g;
}

/* --- 시험 --- */

/* TestFuncs */
static void test_funcs(void) {
    toulmin_error *e = toulmin_registry_check(&tangostd_feature_funcs, "src/feature");
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    toulmin_error_free(e);
}

/* TestArgNum */
static void test_arg_num(void) {
    toulmin_context *ctx = new_ctx();
    double got;
    toulmin_spec *s = in_val("n", toulmin_value_float(0.25));
    ASSERT_TRUE(tangostd__feature_arg_num(ctx, &s, 1, "n", &got) == NULL && got == 0.25);
    toulmin_spec_free(s);
    s = in_val("n", toulmin_value_int(3));
    ASSERT_TRUE(tangostd__feature_arg_num(ctx, &s, 1, "n", &got) == NULL && got == 3);
    toulmin_spec_free(s);
    /* Go int(7): C 값에는 INT(int64) 하나뿐이다 */
    s = in_val("n", toulmin_value_int(7));
    ASSERT_TRUE(tangostd__feature_arg_num(ctx, &s, 1, "n", &got) == NULL && got == 7);
    toulmin_spec_free(s);
    toulmin_error *e;
    s = in_val("n", toulmin_value_string("x"));
    e = tangostd__feature_arg_num(ctx, &s, 1, "n", &got);
    ASSERT_STR_EQ(toulmin_error_message(e), "feature: input \"n\": want a number, got string");
    toulmin_error_free(e);
    toulmin_spec_free(s);
    s = in_val("n", toulmin_value_float(NAN));
    e = tangostd__feature_arg_num(ctx, &s, 1, "n", &got);
    ASSERT_STR_EQ(toulmin_error_message(e), "feature: input \"n\": NaN is not a finite number");
    toulmin_error_free(e);
    toulmin_spec_free(s);
    s = in_val("n", toulmin_value_float(-INFINITY));
    e = tangostd__feature_arg_num(ctx, &s, 1, "n", &got);
    ASSERT_STR_EQ(toulmin_error_message(e), "feature: input \"n\": -Inf is not a finite number");
    toulmin_error_free(e);
    toulmin_spec_free(s);
    e = tangostd__feature_arg_num(ctx, NULL, 0, "n", &got);
    ASSERT_STR_EQ(toulmin_error_message(e), "feature: missing input \"n\"");
    toulmin_error_free(e);
    toulmin_map_context_destroy(ctx);
}

/* TestNonFinite */
static void test_non_finite(void) {
    toulmin_context *ctx = new_ctx();
    bool ev;
    toulmin_spec *s[2] = {in_val("user-id", toulmin_value_string("u1")), in_val("percentage", toulmin_value_float(INFINITY))};
    ASSERT_TRUE(call(tangostd_feature_is_user_in_percentage, ctx, s, 2, &ev) == -1 && ev);
    toulmin_spec_free(s[1]);
    s[1] = in_val("percentage", toulmin_value_float(1.0));
    ASSERT_TRUE(call(tangostd_feature_is_user_in_percentage, ctx, s, 2, &ev) == 1);
    free_specs(s, 2);
    toulmin_map_context_destroy(ctx);
}

/* TestHasAttributeRule */
static void test_has_attribute_rule(void) {
    toulmin_context *ctx = new_ctx();
    bool ev;
    toulmin_spec *attrs = in_val("attributes", map1("plan", toulmin_value_string("pro")));
    toulmin_spec *key_plan = in_val("key", toulmin_value_string("plan"));
    toulmin_spec *key_tier = in_val("key", toulmin_value_string("tier"));
    toulmin_spec *value = in_val("value", toulmin_value_string("pro"));
    tangostd_feature_attribute_spec *pro = tangostd_feature_attribute_spec_new("plan", toulmin_value_string("pro"));
    tangostd_feature_attribute_spec *free_ = tangostd_feature_attribute_spec_new("plan", toulmin_value_string("free"));

    toulmin_spec *s1[2] = {attrs, &pro->base};
    ASSERT_TRUE(call(tangostd_feature_has_attribute, ctx, s1, 2, &ev) == 1 && !ev);
    toulmin_spec *s2[2] = {&free_->base, attrs};
    ASSERT_TRUE(call(tangostd_feature_has_attribute, ctx, s2, 2, &ev) == -1 && !ev);
    toulmin_spec *s3[3] = {attrs, key_plan, value};
    ASSERT_TRUE(call(tangostd_feature_has_attribute, ctx, s3, 3, &ev) == 1 && !ev);
    toulmin_spec *s4[3] = {attrs, key_tier, value};
    ASSERT_TRUE(call(tangostd_feature_has_attribute, ctx, s4, 3, &ev) == -1 && !ev);
    toulmin_spec *s5[2] = {attrs, value};
    ASSERT_TRUE(call(tangostd_feature_has_attribute, ctx, s5, 2, &ev) == -1 && ev);
    toulmin_spec *s6[2] = {attrs, key_plan};
    ASSERT_TRUE(call(tangostd_feature_has_attribute, ctx, s6, 2, &ev) == -1 && ev);
    toulmin_spec *not_map = in_val("attributes", toulmin_value_string("not-a-map"));
    toulmin_spec *s7[2] = {not_map, &pro->base};
    ASSERT_TRUE(call(tangostd_feature_has_attribute, ctx, s7, 2, &ev) == -1 && ev);

    toulmin_spec *all[] = {attrs, key_plan, key_tier, value, not_map};
    free_specs(all, 5);
    tangostd_feature_attribute_spec_free(pro);
    tangostd_feature_attribute_spec_free(free_);
    toulmin_map_context_destroy(ctx);
}

/* TestIsBetaUserRule, TestIsInternalStaffRule, TestIsLegacyBrowserRule */
static void bool_rule_cases(toulmin_verdict_func fn, const char *name) {
    toulmin_context *ctx = new_ctx();
    bool ev;
    toulmin_spec *s = in_val(name, toulmin_value_bool(true));
    ASSERT_TRUE(call(fn, ctx, &s, 1, &ev) == 1 && !ev);
    toulmin_spec_free(s);
    s = in_val(name, toulmin_value_bool(false));
    ASSERT_TRUE(call(fn, ctx, &s, 1, &ev) == -1 && !ev);
    toulmin_spec_free(s);
    ASSERT_TRUE(call(fn, ctx, NULL, 0, &ev) == -1 && !ev);
    s = in_val(name, toulmin_value_string("yes"));
    ASSERT_TRUE(call(fn, ctx, &s, 1, &ev) == -1 && ev);
    toulmin_spec_free(s);
    toulmin_map_context_destroy(ctx);
}

static void test_bool_rules(void) {
    bool_rule_cases(tangostd_feature_is_beta_user, "beta");
    bool_rule_cases(tangostd_feature_is_internal_staff, "internal");
    bool_rule_cases(tangostd_feature_is_legacy_browser, "legacy-browser");
}

/* TestIsRegionRule */
static void test_is_region_rule(void) {
    toulmin_context *ctx = new_ctx();
    bool ev;
    tangostd_feature_region_spec *kr = tangostd_feature_region_spec_new("KR");
    toulmin_spec *user_kr = in_val("user-region", toulmin_value_string("KR"));
    toulmin_spec *user_us = in_val("user-region", toulmin_value_string("US"));
    toulmin_spec *user_123 = in_val("user-region", toulmin_value_int(123));
    toulmin_spec *region_kr = in_val("region", toulmin_value_string("KR"));
    toulmin_spec *region_us = in_val("region", toulmin_value_string("US"));

    toulmin_spec *s1[2] = {user_kr, &kr->base};
    ASSERT_TRUE(call(tangostd_feature_is_region, ctx, s1, 2, &ev) == 1 && !ev);
    toulmin_spec *s2[3] = {&kr->base, user_us, region_us};
    ASSERT_TRUE(call(tangostd_feature_is_region, ctx, s2, 3, &ev) == -1 && !ev);
    toulmin_spec *s3[2] = {user_kr, region_kr};
    ASSERT_TRUE(call(tangostd_feature_is_region, ctx, s3, 2, &ev) == 1 && !ev);
    toulmin_spec *s4[2] = {user_us, region_kr};
    ASSERT_TRUE(call(tangostd_feature_is_region, ctx, s4, 2, &ev) == -1 && !ev);
    toulmin_spec *s5[1] = {user_kr};
    ASSERT_TRUE(call(tangostd_feature_is_region, ctx, s5, 1, &ev) == -1 && ev);
    toulmin_spec *s6[2] = {user_123, &kr->base};
    ASSERT_TRUE(call(tangostd_feature_is_region, ctx, s6, 2, &ev) == -1 && ev);

    toulmin_spec *all[] = {user_kr, user_us, user_123, region_kr, region_us};
    free_specs(all, 5);
    tangostd_feature_region_spec_free(kr);
    toulmin_map_context_destroy(ctx);
}

/* TestIsUserInPercentageRule */
static void test_is_user_in_percentage_rule(void) {
    toulmin_context *ctx = new_ctx();
    bool ev;
    double h = tangostd__feature_hash_percentage("user-123");
    toulmin_spec *id = in_val("user-id", toulmin_value_string("user-123"));
    tangostd_feature_percentage_spec *p100 = tangostd_feature_percentage_spec_new(1.0);
    tangostd_feature_percentage_spec *p0 = tangostd_feature_percentage_spec_new(0);

    toulmin_spec *s1[2] = {&p100->base, id};
    ASSERT_TRUE(call(tangostd_feature_is_user_in_percentage, ctx, s1, 2, &ev) == 1 && !ev);
    toulmin_spec *s2[2] = {id, &p0->base};
    ASSERT_TRUE(call(tangostd_feature_is_user_in_percentage, ctx, s2, 2, &ev) == -1 && !ev);
    toulmin_spec *above = in_val("percentage", toulmin_value_float(h + 0.01));
    toulmin_spec *s3[2] = {id, above};
    ASSERT_TRUE(call(tangostd_feature_is_user_in_percentage, ctx, s3, 2, &ev) == 1 && !ev);
    toulmin_spec *equal = in_val("percentage", toulmin_value_float(h));
    toulmin_spec *s4[2] = {id, equal};
    ASSERT_TRUE(call(tangostd_feature_is_user_in_percentage, ctx, s4, 2, &ev) == -1 && !ev);
    toulmin_spec *one = in_val("percentage", toulmin_value_int(1));
    toulmin_spec *s5[2] = {id, one};
    ASSERT_TRUE(call(tangostd_feature_is_user_in_percentage, ctx, s5, 2, &ev) == 1 && !ev);
    toulmin_spec *s6[1] = {id};
    ASSERT_TRUE(call(tangostd_feature_is_user_in_percentage, ctx, s6, 1, &ev) == -1 && ev);
    toulmin_spec *bad = in_val("user-id", toulmin_value_int(123));
    toulmin_spec *s7[2] = {bad, &p100->base};
    ASSERT_TRUE(call(tangostd_feature_is_user_in_percentage, ctx, s7, 2, &ev) == -1 && ev);

    toulmin_spec *all[] = {id, above, equal, one, bad};
    free_specs(all, 5);
    tangostd_feature_percentage_spec_free(p100);
    tangostd_feature_percentage_spec_free(p0);
    toulmin_map_context_destroy(ctx);
}

/* TestSameAttr */
static void test_same_attr(void) {
    toulmin_context *ctx = new_ctx();
    toulmin_value *attrs = toulmin_value_map();
    toulmin_value *tags = toulmin_value_list();
    toulmin_value_list_append(tags, toulmin_value_string("a"));
    toulmin_value_map_set(attrs, "tags", tags);
    toulmin_value_map_set(attrs, "meta", toulmin_value_map());
    toulmin_value_map_set(attrs, "plan", toulmin_value_string("pro"));
    toulmin_value_map_set(attrs, "nothing", NULL);
    toulmin_value *a_list = toulmin_value_list();
    toulmin_value_list_append(a_list, toulmin_value_string("a"));
    struct { const char *name; const char *key; toulmin_value *value; double want; } cases[] = {
        {"slice attribute vs slice", "tags", a_list, -1},
        {"map attribute vs map", "meta", toulmin_value_map(), -1},
        {"missing key vs nil", "absent", NULL, -1},
        {"present nil vs nil", "nothing", NULL, 1},
        {"present nil vs string", "nothing", toulmin_value_string("x"), -1},
        {"different type", "plan", toulmin_value_int(1), -1},
        {"same string", "plan", toulmin_value_string("pro"), 1},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        toulmin_spec *s[3] = {in_val("attributes", toulmin_value_retain(attrs)),
                              in_val("key", toulmin_value_string(cases[i].key)), in_val("value", cases[i].value)};
        double got = call(tangostd_feature_has_attribute, ctx, s, 3, NULL);
        if (got != cases[i].want) fprintf(stderr, "%s: got %g, want %g\n", cases[i].name, got, cases[i].want);
        ASSERT_TRUE(got == cases[i].want);
        free_specs(s, 3);
    }
    toulmin_value_release(attrs);
    toulmin_map_context_destroy(ctx);
}

/* TestSpecOf */
static void test_spec_of(void) {
    tangostd_feature_region_spec *rs = tangostd_feature_region_spec_new("KR");
    toulmin_spec *user = in_val("user-region", toulmin_value_string("KR"));
    toulmin_spec *specs[2] = {user, &rs->base};
    ASSERT_PTR_EQ(tangostd__feature_region_spec_of(specs, 2), rs);
    ASSERT_NULL(tangostd__feature_percentage_spec_of(specs, 2));
    ASSERT_NULL(tangostd__feature_region_spec_of(NULL, 0));
    toulmin_spec_free(user);
    tangostd_feature_region_spec_free(rs);
}

/* TestAttributeSpec_SpecName, TestPercentageSpec_SpecName, TestRegionSpec_SpecName */
static void test_spec_names(void) {
    tangostd_feature_attribute_spec *a = tangostd_feature_attribute_spec_new("beta", toulmin_value_bool(true));
    tangostd_feature_percentage_spec *p = tangostd_feature_percentage_spec_new(0.5);
    tangostd_feature_region_spec *r = tangostd_feature_region_spec_new("KR");
    ASSERT_STR_EQ(tangostd_feature_attribute_spec_spec_name(a), "AttributeSpec");
    ASSERT_STR_EQ(tangostd_feature_percentage_spec_spec_name(p), "PercentageSpec");
    ASSERT_STR_EQ(tangostd_feature_region_spec_spec_name(r), "RegionSpec");
    ASSERT_STR_EQ(a->base.name(&a->base), "AttributeSpec");
    ASSERT_STR_EQ(p->base.name(&p->base), "PercentageSpec");
    ASSERT_STR_EQ(r->base.name(&r->base), "RegionSpec");
    /* 규칙 ID 정체성: Go ruleID처럼 SpecName + json.Marshal */
    ASSERT_STR_EQ(a->base.id(&a->base), "AttributeSpec{\"Key\":\"beta\",\"Value\":true}");
    ASSERT_STR_EQ(p->base.id(&p->base), "PercentageSpec{\"Percentage\":0.5}");
    ASSERT_STR_EQ(r->base.id(&r->base), "RegionSpec{\"Region\":\"KR\"}");
    tangostd_feature_attribute_spec_free(a);
    tangostd_feature_percentage_spec_free(p);
    tangostd_feature_region_spec_free(r);
}

/* TestAttributeSpec_Validate, TestPercentageSpec_Validate, TestRegionSpec_Validate */
static void test_spec_validate(void) {
    tangostd_feature_attribute_spec *a = tangostd_feature_attribute_spec_new("", toulmin_value_bool(true));
    toulmin_error *e = tangostd_feature_attribute_spec_validate(a);
    ASSERT_STR_EQ(toulmin_error_message(e), "AttributeSpec: Key must not be empty");
    ASSERT_TRUE(a->base.validate(&a->base) == TOULMIN_ERR_INVALID_ARG);
    toulmin_error_free(e);
    tangostd_feature_attribute_spec_free(a);
    a = tangostd_feature_attribute_spec_new("beta", toulmin_value_bool(true));
    ASSERT_NULL(tangostd_feature_attribute_spec_validate(a));
    ASSERT_TRUE(a->base.validate(&a->base) == TOULMIN_OK);
    tangostd_feature_attribute_spec_free(a);

    tangostd_feature_percentage_spec *p = tangostd_feature_percentage_spec_new(-0.1);
    e = tangostd_feature_percentage_spec_validate(p);
    ASSERT_STR_EQ(toulmin_error_message(e), "PercentageSpec: Percentage must be between 0 and 1, got -0.100000");
    toulmin_error_free(e);
    tangostd_feature_percentage_spec_free(p);
    p = tangostd_feature_percentage_spec_new(1.1);
    e = tangostd_feature_percentage_spec_validate(p);
    ASSERT_NOT_NULL(e);
    toulmin_error_free(e);
    tangostd_feature_percentage_spec_free(p);
    p = tangostd_feature_percentage_spec_new(0.5);
    ASSERT_NULL(tangostd_feature_percentage_spec_validate(p));
    tangostd_feature_percentage_spec_free(p);

    tangostd_feature_region_spec *r = tangostd_feature_region_spec_new("");
    e = tangostd_feature_region_spec_validate(r);
    ASSERT_STR_EQ(toulmin_error_message(e), "RegionSpec: Region must not be empty");
    toulmin_error_free(e);
    tangostd_feature_region_spec_free(r);
    r = tangostd_feature_region_spec_new("KR");
    ASSERT_NULL(tangostd_feature_region_spec_validate(r));
    tangostd_feature_region_spec_free(r);
}

/* TestBuildFeatureContext */
static void test_build_feature_context(void) {
    toulmin_value *user = toulmin_value_string("someUser");
    toulmin_value *attrs = map1("beta", toulmin_value_bool(true));
    tangostd_feature_user_context uc = {user, "u-1", "KR", attrs};
    toulmin_context *ctx = tangostd__feature_build_feature_context("myFeature", &uc);
    toulmin_value *v = ctx->get(ctx, "featureName");
    ASSERT_STR_EQ(toulmin_value_as_string(v, NULL), "myFeature");
    ASSERT_PTR_EQ(ctx->get(ctx, "user"), user);
    ASSERT_STR_EQ(toulmin_value_as_string(ctx->get(ctx, "id"), NULL), "u-1");
    ASSERT_STR_EQ(toulmin_value_as_string(ctx->get(ctx, "region"), NULL), "KR");
    ASSERT_NOT_NULL(ctx->get(ctx, "attributes"));
    toulmin_map_context_destroy(ctx);
    toulmin_value_release(user);
    toulmin_value_release(attrs);
}

/* TestFlags_EvaluateTrace_Branches */
static void test_flags_evaluate_trace_branches(void) {
    tangostd_feature_user_context empty = {0};
    tangostd_feature_feature_result *r;
    toulmin_error *e;
    { /* NotRegistered */
        tangostd_feature_flags *f = tangostd_feature_new_flags();
        e = tangostd_feature_flags_evaluate_trace(f, "missing", &empty, &r);
        ASSERT_STR_EQ(toulmin_error_message(e), "feature not registered: missing");
        ASSERT_NULL(r);
        toulmin_error_free(e);
        tangostd_feature_flags_free(f);
    }
    { /* GraphError */
        tangostd_feature_flags *f = tangostd_feature_new_flags();
        toulmin_graph *g = cycle_graph();
        tangostd_feature_flags_register(f, "cycle", g);
        e = tangostd_feature_flags_evaluate_trace(f, "cycle", &empty, &r);
        ASSERT_NOT_NULL(e);
        ASSERT_NULL(r);
        toulmin_error_free(e);
        tangostd_feature_flags_free(f);
        toulmin_graph_destroy(g);
    }
    { /* EmptyGraph */
        tangostd_feature_flags *f = tangostd_feature_new_flags();
        toulmin_graph *g = new_graph("feature:empty");
        tangostd_feature_flags_register(f, "empty", g);
        e = tangostd_feature_flags_evaluate_trace(f, "empty", &empty, &r);
        ASSERT_NULL(e);
        ASSERT_TRUE(r && !r->enabled && r->verdict == -1);
        tangostd_feature_feature_result_free(r);
        tangostd_feature_flags_free(f);
        toulmin_graph_destroy(g);
    }
    { /* Disabled */
        tangostd_feature_flags *f = tangostd_feature_new_flags();
        toulmin_spec *s;
        toulmin_graph *g = beta_graph("feature:dark-mode-off", &s);
        tangostd_feature_flags_register(f, "dark-mode-off", g);
        toulmin_value *attrs = map1("beta", toulmin_value_bool(false));
        tangostd_feature_user_context uc = {NULL, NULL, NULL, attrs};
        e = tangostd_feature_flags_evaluate_trace(f, "dark-mode-off", &uc, &r);
        ASSERT_NULL(e);
        ASSERT_TRUE(r && !r->enabled);
        tangostd_feature_feature_result_free(r);
        toulmin_value_release(attrs);
        tangostd_feature_flags_free(f);
        toulmin_graph_destroy(g);
        toulmin_spec_free(s);
    }
}

/* TestFlags_EvaluateTrace */
static void test_flags_evaluate_trace(void) {
    tangostd_feature_flags *f = tangostd_feature_new_flags();
    toulmin_spec *s;
    toulmin_graph *g = beta_graph("feature:dark-mode", &s);
    tangostd_feature_flags_register(f, "dark-mode", g);
    toulmin_value *attrs = map1("beta", toulmin_value_bool(true));
    tangostd_feature_user_context uc = {NULL, NULL, NULL, attrs};
    tangostd_feature_feature_result *r;
    toulmin_error *e = tangostd_feature_flags_evaluate_trace(f, "dark-mode", &uc, &r);
    ASSERT_NULL(e);
    ASSERT_TRUE(r && r->enabled);
    ASSERT_STR_EQ(r ? r->name : NULL, "dark-mode");
    ASSERT_TRUE(r && r->n_trace > 0);
    tangostd_feature_feature_result_free(r);
    toulmin_value_release(attrs);
    tangostd_feature_flags_free(f);
    toulmin_graph_destroy(g);
    toulmin_spec_free(s);
}

/* TestFlags_IsEnabled_Branches */
static void test_flags_is_enabled_branches(void) {
    tangostd_feature_user_context empty = {0};
    bool enabled = true;
    { /* GraphError */
        tangostd_feature_flags *f = tangostd_feature_new_flags();
        toulmin_graph *g = cycle_graph();
        tangostd_feature_flags_register(f, "cycle", g);
        toulmin_error *e = tangostd_feature_flags_is_enabled(f, "cycle", &empty, &enabled);
        ASSERT_NOT_NULL(e);
        ASSERT_FALSE(enabled);
        toulmin_error_free(e);
        tangostd_feature_flags_free(f);
        toulmin_graph_destroy(g);
    }
    { /* EmptyGraph */
        tangostd_feature_flags *f = tangostd_feature_new_flags();
        toulmin_graph *g = new_graph("feature:empty");
        tangostd_feature_flags_register(f, "empty", g);
        enabled = true;
        ASSERT_NULL(tangostd_feature_flags_is_enabled(f, "empty", &empty, &enabled));
        ASSERT_FALSE(enabled);
        tangostd_feature_flags_free(f);
        toulmin_graph_destroy(g);
    }
}

/* TestFlags_IsEnabled, TestFlags_IsEnabled_Disabled */
static void test_flags_is_enabled(void) {
    bool beta_values[2] = {true, false};
    for (int i = 0; i < 2; i++) {
        tangostd_feature_flags *f = tangostd_feature_new_flags();
        toulmin_spec *s;
        toulmin_graph *g = beta_graph("feature:dark-mode", &s);
        tangostd_feature_flags_register(f, "dark-mode", g);
        toulmin_value *attrs = map1("beta", toulmin_value_bool(beta_values[i]));
        tangostd_feature_user_context uc = {NULL, NULL, NULL, attrs};
        bool enabled = !beta_values[i];
        ASSERT_NULL(tangostd_feature_flags_is_enabled(f, "dark-mode", &uc, &enabled));
        ASSERT_TRUE(enabled == beta_values[i]);
        toulmin_value_release(attrs);
        tangostd_feature_flags_free(f);
        toulmin_graph_destroy(g);
        toulmin_spec_free(s);
    }
}

/* TestFlags_IsEnabled_LegacyDefeat */
static void test_flags_is_enabled_legacy_defeat(void) {
    tangostd_feature_flags *f = tangostd_feature_new_flags();
    toulmin_graph *g = new_graph("feature:dark-mode");
    toulmin_spec *s_beta = in_path2("beta", "attributes", "beta");
    toulmin_spec *s_legacy = in_path2("legacy-browser", "attributes", "legacy_browser");
    toulmin_spec *s_internal = in_path2("internal", "attributes", "internal");
    toulmin_rule *beta = toulmin_rule_with(toulmin_graph_rule_verdict(g, tangostd_feature_is_beta_user, NULL), s_beta);
    toulmin_rule *legacy =
        toulmin_rule_with(toulmin_graph_counter_verdict(g, tangostd_feature_is_legacy_browser, NULL), s_legacy);
    toulmin_rule *internal =
        toulmin_rule_with(toulmin_graph_except_verdict(g, tangostd_feature_is_internal_staff, NULL), s_internal);
    toulmin_rule_attacks(legacy, beta);
    toulmin_rule_attacks(internal, legacy);
    tangostd_feature_flags_register(f, "dark-mode", g);

    /* beta + legacy + internal → internal defeats legacy → enabled */
    toulmin_value *attrs = toulmin_value_map();
    toulmin_value_map_set(attrs, "beta", toulmin_value_bool(true));
    toulmin_value_map_set(attrs, "legacy_browser", toulmin_value_bool(true));
    toulmin_value_map_set(attrs, "internal", toulmin_value_bool(true));
    tangostd_feature_user_context uc = {NULL, NULL, NULL, attrs};
    bool enabled = false;
    toulmin_error *e = tangostd_feature_flags_is_enabled(f, "dark-mode", &uc, &enabled);
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    ASSERT_TRUE(enabled);
    toulmin_error_free(e);
    toulmin_value_release(attrs);
    tangostd_feature_flags_free(f);
    toulmin_graph_destroy(g);
    toulmin_spec_free(s_beta);
    toulmin_spec_free(s_legacy);
    toulmin_spec_free(s_internal);
}

/* TestFlags_IsEnabled_Unregistered */
static void test_flags_is_enabled_unregistered(void) {
    tangostd_feature_flags *f = tangostd_feature_new_flags();
    tangostd_feature_user_context empty = {0};
    bool enabled;
    toulmin_error *e = tangostd_feature_flags_is_enabled(f, "nonexistent", &empty, &enabled);
    ASSERT_STR_EQ(toulmin_error_message(e), "feature not registered: nonexistent");
    toulmin_error_free(e);
    tangostd_feature_flags_free(f);
}

/* 두 기능(a: IsBetaUser, b: IsRegion + RegionSpec KR)을 등록한 Flags로 List를 돌린다. */
static void list_two(const char *region, bool beta, size_t want) {
    tangostd_feature_flags *f = tangostd_feature_new_flags();
    toulmin_spec *s_beta;
    toulmin_graph *g1 = beta_graph("feature:a", &s_beta);
    tangostd_feature_flags_register(f, "a", g1);
    toulmin_graph *g2 = new_graph("feature:b");
    toulmin_spec *s_user = in_path1("user-region", "region");
    tangostd_feature_region_spec *kr = tangostd_feature_region_spec_new("KR");
    toulmin_rule_with(toulmin_rule_with(toulmin_graph_rule_verdict(g2, tangostd_feature_is_region, NULL), s_user),
                      &kr->base);
    tangostd_feature_flags_register(f, "b", g2);

    toulmin_value *attrs = map1("beta", toulmin_value_bool(beta));
    tangostd_feature_user_context uc = {NULL, NULL, region, attrs};
    toulmin_value *active = NULL;
    toulmin_error *e = tangostd_feature_flags_list(f, &uc, &active);
    ASSERT_NULL(e);
    ASSERT_TRUE(toulmin_value_len(active) == want);
    if (want == 2) {
        ASSERT_STR_EQ(toulmin_value_as_string(toulmin_value_list_at(active, 0), NULL), "a");
        ASSERT_STR_EQ(toulmin_value_as_string(toulmin_value_list_at(active, 1), NULL), "b");
    }
    toulmin_value_release(active);
    toulmin_value_release(attrs);
    tangostd_feature_flags_free(f);
    toulmin_graph_destroy(g1);
    toulmin_graph_destroy(g2);
    toulmin_spec_free(s_beta);
    toulmin_spec_free(s_user);
    tangostd_feature_region_spec_free(kr);
}

/* TestFlags_List_Branches */
static void test_flags_list_branches(void) {
    tangostd_feature_user_context empty = {0};
    { /* Error */
        tangostd_feature_flags *f = tangostd_feature_new_flags();
        toulmin_graph *g = cycle_graph();
        tangostd_feature_flags_register(f, "cycle", g);
        toulmin_value *active = toulmin_value_list();
        toulmin_value *keep = active;
        toulmin_error *e = tangostd_feature_flags_list(f, &empty, &active);
        ASSERT_NOT_NULL(e);
        ASSERT_NULL(active);
        toulmin_error_free(e);
        toulmin_value_release(keep);
        tangostd_feature_flags_free(f);
        toulmin_graph_destroy(g);
    }
    /* SomeDisabled */
    list_two("US", false, 0);
    { /* Empty */
        tangostd_feature_flags *f = tangostd_feature_new_flags();
        toulmin_value *active = NULL;
        ASSERT_NULL(tangostd_feature_flags_list(f, &empty, &active));
        ASSERT_TRUE(toulmin_value_len(active) == 0);
        tangostd_feature_flags_free(f);
    }
}

/* TestFlags_List */
static void test_flags_list(void) { list_two("KR", true, 2); }

/* TestFlags_Percentage_Deterministic */
static void test_flags_percentage_deterministic(void) {
    tangostd_feature_flags *f = tangostd_feature_new_flags();
    toulmin_graph *g = new_graph("feature:rollout");
    toulmin_spec *s_id = in_path1("user-id", "id");
    tangostd_feature_percentage_spec *half = tangostd_feature_percentage_spec_new(0.5);
    toulmin_rule_with(toulmin_rule_with(toulmin_graph_rule_verdict(g, tangostd_feature_is_user_in_percentage, NULL), s_id),
                      &half->base);
    tangostd_feature_flags_register(f, "rollout", g);
    tangostd_feature_user_context uc = {NULL, "user-42", NULL, NULL};
    bool r1 = false, r2 = true;
    ASSERT_NULL(tangostd_feature_flags_is_enabled(f, "rollout", &uc, &r1));
    ASSERT_NULL(tangostd_feature_flags_is_enabled(f, "rollout", &uc, &r2));
    ASSERT_TRUE(r1 == r2);
    ASSERT_TRUE(r1 == (tangostd__feature_hash_percentage("user-42") < 0.5));
    tangostd_feature_flags_free(f);
    toulmin_graph_destroy(g);
    toulmin_spec_free(s_id);
    tangostd_feature_percentage_spec_free(half);
}

/* TestFlags_Register */
static void test_flags_register(void) {
    { /* New */
        tangostd_feature_flags *f = tangostd_feature_new_flags();
        toulmin_graph *g = new_graph("feature:a");
        ASSERT_TRUE(tangostd_feature_flags_register(f, "a", g) == TOULMIN_OK);
        ASSERT_TRUE(f->n == 1);
        ASSERT_STR_EQ(f->names[0], "a");
        ASSERT_PTR_EQ(f->graphs[0], g);
        tangostd_feature_flags_free(f);
        toulmin_graph_destroy(g);
    }
    { /* Overwrite */
        tangostd_feature_flags *f = tangostd_feature_new_flags();
        toulmin_graph *g1 = new_graph("feature:a-v1");
        toulmin_graph *g2 = new_graph("feature:a-v2");
        tangostd_feature_flags_register(f, "a", g1);
        tangostd_feature_flags_register(f, "a", g2);
        ASSERT_TRUE(f->n == 1);
        ASSERT_STR_EQ(f->names[0], "a");
        ASSERT_PTR_EQ(f->graphs[0], g2);
        tangostd_feature_flags_free(f);
        toulmin_graph_destroy(g1);
        toulmin_graph_destroy(g2);
    }
}

/* TestHasAttribute_Branches */
static void test_has_attribute_branches(void) {
    bool ev;
    toulmin_spec *attrs = in_path1("attributes", "attributes");
    { /* NoCriterion */
        toulmin_context *ctx = new_ctx();
        ctx->set(ctx, "attributes", map1("plan", toulmin_value_string("pro")));
        ASSERT_TRUE(call(tangostd_feature_has_attribute, ctx, &attrs, 1, &ev) == -1 && ev);
        toulmin_map_context_destroy(ctx);
    }
    { /* NonMapAttributes */
        toulmin_context *ctx = new_ctx();
        ctx->set(ctx, "attributes", toulmin_value_string("not-a-map"));
        tangostd_feature_attribute_spec *as = tangostd_feature_attribute_spec_new("plan", toulmin_value_string("pro"));
        toulmin_spec *s[2] = {attrs, &as->base};
        ASSERT_TRUE(call(tangostd_feature_has_attribute, ctx, s, 2, &ev) == -1 && ev);
        tangostd_feature_attribute_spec_free(as);
        toulmin_map_context_destroy(ctx);
    }
    toulmin_spec_free(attrs);
}

/* TestHasAttribute */
static void test_has_attribute(void) {
    struct { const char *name; const char *attr_val; double want; } cases[] = {
        {"match", "pro", 1},
        {"mismatch", "free", -1},
        {"missing", NULL, -1},
    };
    toulmin_spec *attrs = in_path1("attributes", "attributes");
    for (size_t i = 0; i < 3; i++) {
        toulmin_context *ctx = new_ctx();
        toulmin_value *m = cases[i].attr_val ? map1("plan", toulmin_value_string(cases[i].attr_val)) : toulmin_value_map();
        ctx->set(ctx, "attributes", m);
        tangostd_feature_attribute_spec *as = tangostd_feature_attribute_spec_new("plan", toulmin_value_string("pro"));
        toulmin_spec *s[2] = {attrs, &as->base};
        double got = call(tangostd_feature_has_attribute, ctx, s, 2, NULL);
        if (got != cases[i].want) fprintf(stderr, "%s: got %g\n", cases[i].name, got);
        ASSERT_TRUE(got == cases[i].want);
        tangostd_feature_attribute_spec_free(as);
        toulmin_map_context_destroy(ctx);
    }
    toulmin_spec_free(attrs);
}

/* TestHashPercentageDeterministic */
static void test_hash_percentage_deterministic(void) {
    ASSERT_TRUE(tangostd__feature_hash_percentage("user-abc") == tangostd__feature_hash_percentage("user-abc"));
    /* FNV-1a 32 기준값: "" → 2166136261, "a" → 0xe40c292c */
    ASSERT_TRUE(tangostd__feature_hash_percentage("") == 2166136261.0 / 4294967296.0);
    ASSERT_TRUE(tangostd__feature_hash_percentage("a") == (double)0xe40c292cu / 4294967296.0);
}

/* TestHashPercentageDistribution */
static void test_hash_percentage_distribution(void) {
    int n = 10000, buckets = 10, counts[10] = {0};
    char id[32];
    for (int i = 0; i < n; i++) {
        snprintf(id, sizeof id, "user-%d", i);
        int b = (int)(tangostd__feature_hash_percentage(id) * buckets);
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
        double h = tangostd__feature_hash_percentage(id);
        if (h < 0 || h >= 1) ok = false;
    }
    ASSERT_TRUE(ok);
}

/* TestIsBetaUser_NonMapAttributes, TestIsInternalStaff_NonMapAttributes, TestIsLegacyBrowser_NonMapAttributes */
static void non_map_case(toulmin_verdict_func fn, const char *name, const char *attr) {
    bool ev;
    toulmin_spec *s = in_path2(name, "attributes", attr);
    toulmin_context *ctx = new_ctx();
    ctx->set(ctx, "attributes", toulmin_value_string("not-a-map"));
    ASSERT_TRUE(call(fn, ctx, &s, 1, &ev) == -1 && !ev);
    ctx->set(ctx, "attributes", map1(attr, toulmin_value_string("yes")));
    ASSERT_TRUE(call(fn, ctx, &s, 1, &ev) == -1 && ev);
    toulmin_map_context_destroy(ctx);
    toulmin_spec_free(s);
}

static void test_non_map_attributes(void) {
    non_map_case(tangostd_feature_is_beta_user, "beta", "beta");
    non_map_case(tangostd_feature_is_internal_staff, "internal", "internal");
    non_map_case(tangostd_feature_is_legacy_browser, "legacy-browser", "legacy_browser");
}

/* TestIsBetaUser, TestIsInternalStaff, TestIsLegacyBrowser */
static void attr_cases(toulmin_verdict_func fn, const char *name, const char *attr) {
    toulmin_spec *s = in_path2(name, "attributes", attr);
    struct { int set; double want; } cases[] = {{1, 1}, {0, -1}, {-1, -1}}; /* set, unset, no attr */
    for (int i = 0; i < 3; i++) {
        toulmin_context *ctx = new_ctx();
        ctx->set(ctx, "attributes", cases[i].set < 0 ? toulmin_value_map() : map1(attr, toulmin_value_bool(cases[i].set)));
        ASSERT_TRUE(call(fn, ctx, &s, 1, NULL) == cases[i].want);
        toulmin_map_context_destroy(ctx);
    }
    toulmin_spec_free(s);
}

static void test_attr_rules(void) {
    attr_cases(tangostd_feature_is_beta_user, "beta", "beta");
    attr_cases(tangostd_feature_is_internal_staff, "internal", "internal");
    attr_cases(tangostd_feature_is_legacy_browser, "legacy-browser", "legacy_browser");
}

/* TestIsRegion_Branches */
static void test_is_region_branches(void) {
    bool ev;
    toulmin_spec *user = in_path1("user-region", "region");
    { /* NoCriterion */
        toulmin_context *ctx = new_ctx();
        ctx->set(ctx, "region", toulmin_value_string("KR"));
        ASSERT_TRUE(call(tangostd_feature_is_region, ctx, &user, 1, &ev) == -1 && ev);
        toulmin_map_context_destroy(ctx);
    }
    { /* NonStringRegion */
        toulmin_context *ctx = new_ctx();
        ctx->set(ctx, "region", toulmin_value_int(123));
        tangostd_feature_region_spec *kr = tangostd_feature_region_spec_new("KR");
        toulmin_spec *s[2] = {user, &kr->base};
        ASSERT_TRUE(call(tangostd_feature_is_region, ctx, s, 2, &ev) == -1 && ev);
        tangostd_feature_region_spec_free(kr);
        toulmin_map_context_destroy(ctx);
    }
    toulmin_spec_free(user);
}

/* TestIsRegion */
static void test_is_region(void) {
    struct { const char *region, *back; double want; } cases[] = {{"KR", "KR", 1}, {"US", "KR", -1}};
    toulmin_spec *user = in_path1("user-region", "region");
    for (int i = 0; i < 2; i++) {
        toulmin_context *ctx = new_ctx();
        ctx->set(ctx, "region", toulmin_value_string(cases[i].region));
        tangostd_feature_region_spec *rs = tangostd_feature_region_spec_new(cases[i].back);
        toulmin_spec *s[2] = {user, &rs->base};
        ASSERT_TRUE(call(tangostd_feature_is_region, ctx, s, 2, NULL) == cases[i].want);
        tangostd_feature_region_spec_free(rs);
        toulmin_map_context_destroy(ctx);
    }
    toulmin_spec_free(user);
}

/* TestIsUserInPercentage_Branches */
static void test_is_user_in_percentage_branches(void) {
    bool ev;
    toulmin_spec *id = in_path1("user-id", "id");
    { /* NoCriterion */
        toulmin_context *ctx = new_ctx();
        ctx->set(ctx, "id", toulmin_value_string("user-123"));
        ASSERT_TRUE(call(tangostd_feature_is_user_in_percentage, ctx, &id, 1, &ev) == -1 && ev);
        toulmin_map_context_destroy(ctx);
    }
    { /* NonStringID */
        toulmin_context *ctx = new_ctx();
        ctx->set(ctx, "id", toulmin_value_int(123));
        tangostd_feature_percentage_spec *p = tangostd_feature_percentage_spec_new(1.0);
        toulmin_spec *s[2] = {id, &p->base};
        ASSERT_TRUE(call(tangostd_feature_is_user_in_percentage, ctx, s, 2, &ev) == -1 && ev);
        tangostd_feature_percentage_spec_free(p);
        toulmin_map_context_destroy(ctx);
    }
    toulmin_spec_free(id);
}

/* TestIsUserInPercentage */
static void test_is_user_in_percentage(void) {
    double h = tangostd__feature_hash_percentage("user-123");
    toulmin_context *ctx = new_ctx();
    ctx->set(ctx, "id", toulmin_value_string("user-123"));
    toulmin_spec *id = in_path1("user-id", "id");
    double pcts[4] = {1.0, 0.0, h + 0.01, h + 0.01};
    double got[4];
    for (int i = 0; i < 4; i++) {
        tangostd_feature_percentage_spec *p = tangostd_feature_percentage_spec_new(pcts[i]);
        toulmin_spec *s[2] = {id, &p->base};
        got[i] = call(tangostd_feature_is_user_in_percentage, ctx, s, 2, NULL);
        tangostd_feature_percentage_spec_free(p);
    }
    ASSERT_TRUE(got[0] == 1);
    ASSERT_TRUE(got[1] == -1);
    ASSERT_TRUE(got[2] == got[3]);
    toulmin_spec_free(id);
    toulmin_map_context_destroy(ctx);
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
    test_flags_evaluate_trace_branches();
    test_flags_evaluate_trace();
    test_flags_is_enabled_branches();
    test_flags_is_enabled();
    test_flags_is_enabled_legacy_defeat();
    test_flags_is_enabled_unregistered();
    test_flags_list_branches();
    test_flags_list();
    test_flags_percentage_deterministic();
    test_flags_register();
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
