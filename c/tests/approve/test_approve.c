#define _POSIX_C_SOURCE 200809L
#include <tangostd/approve.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "../../src/approve/approve_internal.h"
#include "test.h"

/* --- 시험 도우미 --- */

static toulmin_spec *in_val(const char *name, toulmin_value *v) { return toulmin_in_spec_value(name, v); }
static toulmin_spec *in_str(const char *name, const char *s) { return toulmin_in_spec_value(name, toulmin_value_string(s)); }
static toulmin_spec *in_int(const char *name, int64_t i) { return toulmin_in_spec_value(name, toulmin_value_int(i)); }
static toulmin_spec *in_flt(const char *name, double f) { return toulmin_in_spec_value(name, toulmin_value_float(f)); }
static toulmin_spec *in_path(const char *name, const char *key) { return toulmin_in_spec_path(name, &key, 1); }

static toulmin_context *new_ctx(void) {
    toulmin_context *ctx = toulmin_map_context_create();
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    return ctx;
}
static void free_specs(toulmin_spec **s, size_t n) {
    for (size_t i = 0; i < n; i++) toulmin_spec_free(s[i]);
}
static toulmin_value *budget_value(tangostd_approve_budget *b) {
    return toulmin_value_ptr(TANGOSTD_APPROVE_BUDGET_TYPE, b, NULL);
}

/* rule을 불러 verdict와 근거가 오류인지 본다. 근거는 놓는다. */
static void expect_rule(toulmin_verdict_func fn, toulmin_context *ctx, toulmin_spec **s, size_t n, double want,
                        bool want_err, const char *label) {
    double v = 0;
    void *ev = NULL;
    toulmin_status st = fn(ctx, s, n, NULL, &v, &ev);
    bool is_err = ev && toulmin_value_kind_of(ev) == TOULMIN_VALUE_ERROR;
    bool ok = st == TOULMIN_OK && v == want && is_err == want_err;
    if (!ok) fprintf(stderr, "  case %s: got %g err=%d\n", label, v, is_err);
    ASSERT_TRUE(ok);
    toulmin_value_release(ev);
}

/* mockOrgTree: managers[requester] == approver */
typedef struct mock_org_tree {
    const char *const *requesters;
    const char *const *managers;
    size_t n;
} mock_org_tree;
static bool mock_is_direct_manager(void *self, const char *approver_id, const char *requester_id) {
    const mock_org_tree *m = self;
    for (size_t i = 0; i < m->n; i++)
        if (strcmp(m->requesters[i], requester_id) == 0) return strcmp(m->managers[i], approver_id) == 0;
    return approver_id[0] == '\0'; /* Go: 없는 키는 "" */
}
static int mock_level(void *self, const char *user_id) {
    (void)self;
    (void)user_id;
    return 0;
}

static const char *const emp_req[] = {"emp-1"};
static const char *const emp_mgr[] = {"mgr-1"};
static mock_org_tree emp_org = {emp_req, emp_mgr, 1};
static tangostd_approve_org_tree emp_tree = {&emp_org, mock_is_direct_manager, mock_level};

/* TestFuncs */
static void test_funcs(void) {
    toulmin_error *e = toulmin_registry_check(&tangostd_approve_funcs, "src/approve");
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    toulmin_error_free(e);
}

/* TestApproverSpecSpecName / TestApproverSpecValidate */
static void test_approver_spec(void) {
    tangostd_approve_approver_spec a, b;
    ASSERT_TRUE(tangostd_approve_approver_spec_init(&a, NULL, 0) == TOULMIN_OK);
    ASSERT_TRUE(tangostd_approve_approver_spec_init(&b, "manager", 3) == TOULMIN_OK);
    ASSERT_STR_EQ(tangostd_approve_approver_spec_spec_name(&a), "ApproverSpec");
    ASSERT_STR_EQ(tangostd_approve_approver_spec_spec_name(&b), "ApproverSpec");
    ASSERT_STR_EQ(b.base.name(&b.base), "ApproverSpec");
    ASSERT_NULL(tangostd_approve_approver_spec_validate(&a));
    ASSERT_NULL(tangostd_approve_approver_spec_validate(&b));
    ASSERT_TRUE(b.base.validate(&b.base) == TOULMIN_OK);
    ASSERT_STR_EQ(b.base.id(&b.base), "ApproverSpec{\"Role\":\"manager\",\"Level\":3}");
    tangostd_approve_approver_spec_clear(&a);
    tangostd_approve_approver_spec_clear(&b);
}

/* TestThresholdSpecSpecName / TestThresholdSpecValidate */
static void test_threshold_spec(void) {
    tangostd_approve_threshold_spec z, p;
    ASSERT_TRUE(tangostd_approve_threshold_spec_init(&z, 0) == TOULMIN_OK);
    ASSERT_TRUE(tangostd_approve_threshold_spec_init(&p, 10000) == TOULMIN_OK);
    ASSERT_STR_EQ(tangostd_approve_threshold_spec_spec_name(&z), "ThresholdSpec");
    ASSERT_STR_EQ(tangostd_approve_threshold_spec_spec_name(&p), "ThresholdSpec");
    ASSERT_STR_EQ(p.base.id(&p.base), "ThresholdSpec{\"Max\":10000}");
    const double maxes[] = {-1, 0, 10000};
    const bool want_err[] = {true, true, false};
    for (size_t i = 0; i < 3; i++) {
        tangostd_approve_threshold_spec s;
        tangostd_approve_threshold_spec_init(&s, maxes[i]);
        toulmin_error *e = tangostd_approve_threshold_spec_validate(&s);
        ASSERT_TRUE((e != NULL) == want_err[i]);
        if (e) ASSERT_STR_EQ(toulmin_error_message(e), "ThresholdSpec: max must be positive");
        ASSERT_TRUE((s.base.validate(&s.base) != TOULMIN_OK) == want_err[i]);
        toulmin_error_free(e);
        tangostd_approve_threshold_spec_clear(&s);
    }
    tangostd_approve_threshold_spec_clear(&z);
    tangostd_approve_threshold_spec_clear(&p);
}

/* TestBuildApproveContext */
static void test_build_approve_context(void) {
    toulmin_value *req_meta = toulmin_value_map();
    toulmin_value_map_set(req_meta, "trip", toulmin_value_string("seoul"));
    toulmin_value *ac_meta = toulmin_value_map();
    toulmin_value_map_set(ac_meta, "region", toulmin_value_string("kr"));
    toulmin_value *approver = toulmin_value_string("some-approver");
    const char *const r[] = {"u1"};
    const char *const m[] = {"m1"};
    mock_org_tree org = {r, m, 1};
    tangostd_approve_org_tree tree = {&org, mock_is_direct_manager, mock_level};
    tangostd_approve_budget budget = {500, false};
    tangostd_approve_approval_request req = {1234.5, "travel", "u1", "flight tickets", req_meta};
    tangostd_approve_approval_context ac = {approver, "m1", "manager", 2, &budget, &tree, ac_meta};

    toulmin_context *ctx = tangostd__approve_build_context(&req, &ac);
    ASSERT_NOT_NULL(ctx);
    toulmin_value *v;
#define GET(k) (v = ctx->get(ctx, k))
    ASSERT_TRUE(GET("amount") && toulmin_value_as_float(v) == 1234.5);
    ASSERT_STR_EQ(GET("category") ? toulmin_value_as_string(v, NULL) : NULL, "travel");
    ASSERT_STR_EQ(GET("requesterID") ? toulmin_value_as_string(v, NULL) : NULL, "u1");
    ASSERT_STR_EQ(GET("description") ? toulmin_value_as_string(v, NULL) : NULL, "flight tickets");
    ASSERT_PTR_EQ(GET("requestMetadata"), req_meta);
    ASSERT_PTR_EQ(GET("approver"), approver);
    ASSERT_STR_EQ(GET("approverID") ? toulmin_value_as_string(v, NULL) : NULL, "m1");
    ASSERT_STR_EQ(GET("approverRole") ? toulmin_value_as_string(v, NULL) : NULL, "manager");
    ASSERT_TRUE(GET("approverLevel") && toulmin_value_as_int(v) == 2);
    ASSERT_TRUE(GET("budget") && toulmin_value_ptr_data(v) == &budget);
    ASSERT_STR_EQ(toulmin_value_ptr_type(v), TANGOSTD_APPROVE_BUDGET_TYPE);
    ASSERT_TRUE(GET("orgTree") && toulmin_value_ptr_data(v) == &tree);
    ASSERT_STR_EQ(toulmin_value_ptr_type(v), TANGOSTD_APPROVE_ORG_TREE_TYPE);
    ASSERT_PTR_EQ(GET("metadata"), ac_meta);
#undef GET
    toulmin_map_context_destroy(ctx);
    toulmin_value_release(req_meta);
    toulmin_value_release(ac_meta);
    toulmin_value_release(approver);
}

static void test_num_arg(void) {
    struct { const char *name; toulmin_spec *s; double want; bool want_err; } cases[] = {
        {"missing", NULL, 0, true},
        {"float64", in_flt("n", 1.5), 1.5, false},
        {"int64", in_int("n", 7), 7, false},
        {"int", in_int("n", 3), 3, false}, /* C에는 int64만 있다 */
        {"nil", in_val("n", NULL), 0, true},
        {"string", in_str("n", "5"), 0, true},
        {"NaN", in_flt("n", NAN), 0, true},
        {"+Inf", in_flt("n", INFINITY), 0, true},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        toulmin_context *ctx = new_ctx();
        double got = -99;
        toulmin_error *err = tangostd__approve_num_arg(ctx, &cases[i].s, cases[i].s ? 1 : 0, "n", &got);
        bool ok = (err != NULL) == cases[i].want_err && got == cases[i].want;
        if (!ok) fprintf(stderr, "  case %s: got %g err %s\n", cases[i].name, got, toulmin_error_message(err));
        ASSERT_TRUE(ok);
        toulmin_error_free(err);
        toulmin_spec_free(cases[i].s);
        toulmin_map_context_destroy(ctx);
    }
    /* 오류 문구(Go와 같음) */
    toulmin_context *ctx = new_ctx();
    double got;
    toulmin_spec *s = in_flt("n", -INFINITY);
    toulmin_error *err = tangostd__approve_num_arg(ctx, &s, 1, "n", &got);
    ASSERT_STR_EQ(toulmin_error_message(err), "approve: input \"n\": -Inf is not a finite number");
    toulmin_error_free(err);
    toulmin_spec_free(s);
    s = in_str("n", "5");
    err = tangostd__approve_num_arg(ctx, &s, 1, "n", &got);
    ASSERT_STR_EQ(toulmin_error_message(err), "approve: input \"n\": want a number, got string");
    toulmin_error_free(err);
    toulmin_spec_free(s);
    toulmin_map_context_destroy(ctx);
}

/* TestNonFinite */
static void test_non_finite(void) {
    toulmin_context *ctx = new_ctx();
    tangostd_approve_budget budget = {1000, false};
    struct { const char *name; toulmin_verdict_func fn; toulmin_spec *s[2]; double want; } cases[] = {
        {"IsSmallAmount NaN", tangostd_approve_is_small_amount, {in_flt("amount", NAN), in_flt("max", 100)}, -1},
        {"IsSmallAmount -Inf", tangostd_approve_is_small_amount, {in_flt("amount", -INFINITY), in_flt("max", 100)}, -1},
        {"IsSmallAmount ok", tangostd_approve_is_small_amount, {in_flt("amount", 50), in_flt("max", 100)}, 1},
        {"IsUnderBudget NaN", tangostd_approve_is_under_budget, {in_flt("amount", NAN), in_val("budget", budget_value(&budget))}, -1},
        {"IsUnderBudget ok", tangostd_approve_is_under_budget, {in_flt("amount", 10), in_val("budget", budget_value(&budget))}, 1},
        {"IsAboveLevel +Inf", tangostd_approve_is_above_level, {in_flt("approver-level", INFINITY), in_int("level", 3)}, -1},
        {"HasApprovalRole empty vs empty", tangostd_approve_has_approval_role, {in_str("approver-role", ""), in_str("role", "")}, -1},
        {"HasApprovalRole same", tangostd_approve_has_approval_role, {in_str("approver-role", "cfo"), in_str("role", "cfo")}, 1},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        double v = 0;
        void *ev = NULL;
        cases[i].fn(ctx, cases[i].s, 2, NULL, &v, &ev);
        if (v != cases[i].want) fprintf(stderr, "  case %s: got %g\n", cases[i].name, v);
        ASSERT_TRUE(v == cases[i].want);
        toulmin_value_release(ev);
        free_specs(cases[i].s, 2);
    }
    toulmin_map_context_destroy(ctx);
}

/* TestHasApprovalRoleInputs */
static void test_has_approval_role_inputs(void) {
    tangostd_approve_approver_spec fin, mgr;
    tangostd_approve_approver_spec_init(&fin, "finance", 0);
    tangostd_approve_approver_spec_init(&mgr, "manager", 0);
    toulmin_context *ctx = new_ctx();
    ctx->set(ctx, "approverRole", toulmin_value_string("manager"));
    struct { const char *name; toulmin_spec *s[2]; size_t n; double want; bool err; } cases[] = {
        {"missing approver-role", {&fin.base}, 1, -1, true},
        {"spec match", {in_str("approver-role", "finance"), &fin.base}, 2, 1, false},
        {"spec mismatch", {in_str("approver-role", "finance"), &mgr.base}, 2, -1, false},
        {"role input match", {in_str("approver-role", "finance"), in_str("role", "finance")}, 2, 1, false},
        {"role input mismatch", {in_str("approver-role", "finance"), in_str("role", "ceo")}, 2, -1, false},
        {"role input missing", {in_str("approver-role", "finance")}, 1, -1, true},
        {"approver-role from ctx path", {in_path("approver-role", "approverRole"), &mgr.base}, 2, 1, false},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        expect_rule(tangostd_approve_has_approval_role, ctx, cases[i].s, cases[i].n, cases[i].want, cases[i].err,
                    cases[i].name);
        free_specs(cases[i].s, cases[i].n);
    }
    toulmin_map_context_destroy(ctx);
    tangostd_approve_approver_spec_clear(&fin);
    tangostd_approve_approver_spec_clear(&mgr);
}

/* TestIsAboveLevelInputs */
static void test_is_above_level_inputs(void) {
    tangostd_approve_approver_spec l1, l2, l3, l4;
    tangostd_approve_approver_spec_init(&l1, "", 1);
    tangostd_approve_approver_spec_init(&l2, "", 2);
    tangostd_approve_approver_spec_init(&l3, "", 3);
    tangostd_approve_approver_spec_init(&l4, "", 4);
    toulmin_context *ctx = new_ctx();
    ctx->set(ctx, "approverLevel", toulmin_value_int(5));
    struct { const char *name; toulmin_spec *s[2]; size_t n; double want; bool err; } cases[] = {
        {"missing approver-level", {&l1.base}, 1, -1, true},
        {"non-numeric approver-level", {in_str("approver-level", "high"), &l1.base}, 2, -1, true},
        {"spec above", {in_int("approver-level", 3), &l2.base}, 2, 1, false},
        {"spec equal", {in_int("approver-level", 3), &l3.base}, 2, 1, false},
        {"spec below", {in_int("approver-level", 3), &l4.base}, 2, -1, false},
        {"level input above", {in_int("approver-level", 3), in_int("level", 2)}, 2, 1, false},
        {"level input below", {in_int("approver-level", 3), in_int("level", 5)}, 2, -1, false},
        {"level input missing", {in_int("approver-level", 3)}, 1, -1, true},
        {"approver-level int from ctx path", {in_path("approver-level", "approverLevel"), in_int("level", 5)}, 2, 1, false},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        expect_rule(tangostd_approve_is_above_level, ctx, cases[i].s, cases[i].n, cases[i].want, cases[i].err,
                    cases[i].name);
        free_specs(cases[i].s, cases[i].n);
    }
    toulmin_map_context_destroy(ctx);
    tangostd_approve_approver_spec_clear(&l1);
    tangostd_approve_approver_spec_clear(&l2);
    tangostd_approve_approver_spec_clear(&l3);
    tangostd_approve_approver_spec_clear(&l4);
}

/* TestIsBudgetFrozenInputs */
static void test_is_budget_frozen_inputs(void) {
    tangostd_approve_budget frozen = {0, true}, open = {0, false}, ctx_b = {0, true};
    toulmin_context *ctx = new_ctx();
    ctx->set(ctx, "budget", budget_value(&ctx_b));
    struct { const char *name; toulmin_spec *s[1]; size_t n; double want; bool err; } cases[] = {
        {"frozen", {in_val("budget", budget_value(&frozen))}, 1, 1, false},
        {"not frozen", {in_val("budget", budget_value(&open))}, 1, -1, false},
        {"frozen from ctx path", {in_path("budget", "budget")}, 1, 1, false},
        {"missing", {NULL}, 0, -1, true},
        {"wrong type", {in_str("budget", "not-a-budget")}, 1, -1, true},
        {"nil budget", {in_val("budget", budget_value(NULL))}, 1, -1, true},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        expect_rule(tangostd_approve_is_budget_frozen, ctx, cases[i].s, cases[i].n, cases[i].want, cases[i].err,
                    cases[i].name);
        free_specs(cases[i].s, cases[i].n);
    }
    toulmin_map_context_destroy(ctx);
}

static toulmin_value *tree_value(tangostd_approve_org_tree *t) {
    return toulmin_value_ptr(TANGOSTD_APPROVE_ORG_TREE_TYPE, t, NULL);
}

/* TestIsDirectManagerInputs */
static void test_is_direct_manager_inputs(void) {
    struct { const char *name; toulmin_spec *s[3]; size_t n; double want; bool err; } cases[] = {
        {"direct manager", {in_val("org-tree", tree_value(&emp_tree)), in_str("approver-id", "mgr-1"), in_str("requester-id", "emp-1")}, 3, 1, false},
        {"not direct manager", {in_val("org-tree", tree_value(&emp_tree)), in_str("approver-id", "mgr-2"), in_str("requester-id", "emp-1")}, 3, -1, false},
        {"missing org-tree", {in_str("approver-id", "mgr-1"), in_str("requester-id", "emp-1")}, 2, -1, true},
        {"wrong-type org-tree", {in_str("org-tree", "not-a-tree"), in_str("approver-id", "mgr-1"), in_str("requester-id", "emp-1")}, 3, -1, true},
        {"nil org-tree", {in_val("org-tree", NULL), in_str("approver-id", "mgr-1"), in_str("requester-id", "emp-1")}, 3, -1, true},
        {"missing approver-id", {in_val("org-tree", tree_value(&emp_tree)), in_str("requester-id", "emp-1")}, 2, -1, true},
        {"missing requester-id", {in_val("org-tree", tree_value(&emp_tree)), in_str("approver-id", "mgr-1")}, 2, -1, true},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        toulmin_context *ctx = new_ctx();
        expect_rule(tangostd_approve_is_direct_manager, ctx, cases[i].s, cases[i].n, cases[i].want, cases[i].err,
                    cases[i].name);
        free_specs(cases[i].s, cases[i].n);
        toulmin_map_context_destroy(ctx);
    }
}

/* TestIsSmallAmountInputs */
static void test_is_small_amount_inputs(void) {
    tangostd_approve_threshold_spec t10k, t20k, t5k;
    tangostd_approve_threshold_spec_init(&t10k, 10000);
    tangostd_approve_threshold_spec_init(&t20k, 20000);
    tangostd_approve_threshold_spec_init(&t5k, 5000);
    toulmin_context *ctx = new_ctx();
    ctx->set(ctx, "amount", toulmin_value_float(5000));
    struct { const char *name; toulmin_spec *s[2]; size_t n; double want; bool err; } cases[] = {
        {"missing amount", {&t10k.base}, 1, -1, true},
        {"non-numeric amount", {in_str("amount", "5000"), &t10k.base}, 2, -1, true},
        {"spec small", {in_int("amount", 10000), &t20k.base}, 2, 1, false},
        {"spec equal", {in_int("amount", 10000), &t10k.base}, 2, 1, false},
        {"spec large", {in_int("amount", 10000), &t5k.base}, 2, -1, false},
        {"max input small", {in_int("amount", 10000), in_int("max", 10000)}, 2, 1, false},
        {"max input large", {in_int("amount", 10000), in_int("max", 9999)}, 2, -1, false},
        {"max input missing", {in_int("amount", 10000)}, 1, -1, true},
        {"amount float64 from ctx path", {in_path("amount", "amount"), &t10k.base}, 2, 1, false},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        expect_rule(tangostd_approve_is_small_amount, ctx, cases[i].s, cases[i].n, cases[i].want, cases[i].err,
                    cases[i].name);
        free_specs(cases[i].s, cases[i].n);
    }
    toulmin_map_context_destroy(ctx);
    tangostd_approve_threshold_spec_clear(&t10k);
    tangostd_approve_threshold_spec_clear(&t20k);
    tangostd_approve_threshold_spec_clear(&t5k);
}

/* TestIsUnderBudgetInputs */
static void test_is_under_budget_inputs(void) {
    tangostd_approve_budget b20k = {20000, false}, b10k = {10000, false}, b5k = {5000, false}, ctx_b = {10000, false};
    toulmin_context *ctx = new_ctx();
    ctx->set(ctx, "amount", toulmin_value_float(5000));
    ctx->set(ctx, "budget", budget_value(&ctx_b));
    struct { const char *name; toulmin_spec *s[2]; size_t n; double want; bool err; } cases[] = {
        {"under", {in_int("amount", 10000), in_val("budget", budget_value(&b20k))}, 2, 1, false},
        {"equal", {in_int("amount", 10000), in_val("budget", budget_value(&b10k))}, 2, 1, false},
        {"over", {in_int("amount", 10000), in_val("budget", budget_value(&b5k))}, 2, -1, false},
        {"from ctx paths", {in_path("amount", "amount"), in_path("budget", "budget")}, 2, 1, false},
        {"missing amount", {in_val("budget", budget_value(&b20k))}, 1, -1, true},
        {"missing budget", {in_int("amount", 10000)}, 1, -1, true},
        {"wrong-type budget", {in_int("amount", 10000), in_str("budget", "not-a-budget")}, 2, -1, true},
        {"nil budget", {in_int("amount", 10000), in_val("budget", budget_value(NULL))}, 2, -1, true},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        expect_rule(tangostd_approve_is_under_budget, ctx, cases[i].s, cases[i].n, cases[i].want, cases[i].err,
                    cases[i].name);
        free_specs(cases[i].s, cases[i].n);
    }
    toulmin_map_context_destroy(ctx);
}

static toulmin_value *meta_map(const char *key, toulmin_value *v) {
    toulmin_value *m = toulmin_value_map();
    if (key) toulmin_value_map_set(m, key, v);
    return m;
}

/* TestIsUrgentInputs */
static void test_is_urgent_inputs(void) {
    toulmin_context *ctx = new_ctx();
    ctx->set(ctx, "requestMetadata", meta_map("urgent", toulmin_value_bool(true)));
    struct { const char *name; toulmin_spec *s[1]; size_t n; double want; bool err; } cases[] = {
        {"urgent from ctx path", {in_path("request-metadata", "requestMetadata")}, 1, 1, false},
        {"no urgent key", {in_val("request-metadata", meta_map(NULL, NULL))}, 1, -1, false},
        {"nil map", {in_val("request-metadata", meta_map(NULL, NULL))}, 1, -1, false}, /* C에는 typed nil 맵이 없다: 빈 맵 */
        {"non-bool urgent", {in_val("request-metadata", meta_map("urgent", toulmin_value_string("yes")))}, 1, -1, false},
        {"missing", {NULL}, 0, -1, true},
        {"wrong type", {in_str("request-metadata", "not-a-map")}, 1, -1, true},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        expect_rule(tangostd_approve_is_urgent, ctx, cases[i].s, cases[i].n, cases[i].want, cases[i].err,
                    cases[i].name);
        free_specs(cases[i].s, cases[i].n);
    }
    toulmin_map_context_destroy(ctx);
}

/* TestHasApprovalRole */
static void test_has_approval_role(void) {
    const char *roles[] = {"finance", "finance"};
    const char *haves[] = {"finance", "manager"};
    const double wants[] = {1, -1};
    for (size_t i = 0; i < 2; i++) {
        tangostd_approve_approver_spec ab;
        tangostd_approve_approver_spec_init(&ab, roles[i], 0);
        toulmin_context *ctx = new_ctx();
        ctx->set(ctx, "approverRole", toulmin_value_string(haves[i]));
        toulmin_spec *s[2] = {in_path("approver-role", "approverRole"), &ab.base};
        expect_rule(tangostd_approve_has_approval_role, ctx, s, 2, wants[i], false, haves[i]);
        free_specs(s, 2);
        toulmin_map_context_destroy(ctx);
        tangostd_approve_approver_spec_clear(&ab);
    }
}

/* TestIsAboveLevel */
static void test_is_above_level(void) {
    const int levels[] = {5, 3, 2};
    const double wants[] = {1, 1, -1};
    for (size_t i = 0; i < 3; i++) {
        tangostd_approve_approver_spec ab;
        tangostd_approve_approver_spec_init(&ab, "", 3);
        toulmin_context *ctx = new_ctx();
        ctx->set(ctx, "approverLevel", toulmin_value_int(levels[i]));
        toulmin_spec *s[2] = {in_path("approver-level", "approverLevel"), &ab.base};
        expect_rule(tangostd_approve_is_above_level, ctx, s, 2, wants[i], false, "level");
        free_specs(s, 2);
        toulmin_map_context_destroy(ctx);
        tangostd_approve_approver_spec_clear(&ab);
    }
}

/* TestIsBudgetFrozen */
static void test_is_budget_frozen(void) {
    const bool frozen[] = {true, false};
    const double wants[] = {1, -1};
    for (size_t i = 0; i < 2; i++) {
        tangostd_approve_budget b = {0, frozen[i]};
        toulmin_context *ctx = new_ctx();
        ctx->set(ctx, "budget", budget_value(&b));
        toulmin_spec *s[1] = {in_path("budget", "budget")};
        expect_rule(tangostd_approve_is_budget_frozen, ctx, s, 1, wants[i], false, "frozen");
        free_specs(s, 1);
        toulmin_map_context_destroy(ctx);
    }
}

static void test_is_direct_manager(void) {
    toulmin_spec *s[3] = {in_path("org-tree", "orgTree"), in_path("approver-id", "approverID"),
                          in_path("requester-id", "requesterID")};
    const char *ids[] = {"mgr-1", "mgr-2"};
    const double wants[] = {1, -1};
    for (size_t i = 0; i < 2; i++) {
        toulmin_context *ctx = new_ctx();
        ctx->set(ctx, "requesterID", toulmin_value_string("emp-1"));
        ctx->set(ctx, "approverID", toulmin_value_string(ids[i]));
        ctx->set(ctx, "orgTree", tree_value(&emp_tree));
        expect_rule(tangostd_approve_is_direct_manager, ctx, s, 3, wants[i], false, ids[i]);
        toulmin_map_context_destroy(ctx);
    }
    free_specs(s, 3);
}

/* TestIsSmallAmount */
static void test_is_small_amount(void) {
    const double amounts[] = {5000, 10000, 15000};
    const double wants[] = {1, 1, -1};
    for (size_t i = 0; i < 3; i++) {
        tangostd_approve_threshold_spec ts;
        tangostd_approve_threshold_spec_init(&ts, 10000);
        toulmin_context *ctx = new_ctx();
        ctx->set(ctx, "amount", toulmin_value_float(amounts[i]));
        toulmin_spec *s[2] = {in_path("amount", "amount"), &ts.base};
        expect_rule(tangostd_approve_is_small_amount, ctx, s, 2, wants[i], false, "amount");
        free_specs(s, 2);
        toulmin_map_context_destroy(ctx);
        tangostd_approve_threshold_spec_clear(&ts);
    }
}

/* TestIsUnderBudget */
static void test_is_under_budget(void) {
    toulmin_spec *s[2] = {in_path("amount", "amount"), in_path("budget", "budget")};
    const double amounts[] = {5000, 10000, 15000};
    const double wants[] = {1, 1, -1};
    for (size_t i = 0; i < 3; i++) {
        tangostd_approve_budget b = {10000, false};
        toulmin_context *ctx = new_ctx();
        ctx->set(ctx, "amount", toulmin_value_float(amounts[i]));
        ctx->set(ctx, "budget", budget_value(&b));
        expect_rule(tangostd_approve_is_under_budget, ctx, s, 2, wants[i], false, "amount");
        toulmin_map_context_destroy(ctx);
    }
    free_specs(s, 2);
}

/* TestIsUrgent */
static void test_is_urgent(void) {
    toulmin_value *metas[] = {meta_map("urgent", toulmin_value_bool(true)), meta_map(NULL, NULL),
                              meta_map(NULL, NULL) /* nil meta: 빈 맵 */};
    const double wants[] = {1, -1, -1};
    for (size_t i = 0; i < 3; i++) {
        toulmin_context *ctx = new_ctx();
        ctx->set(ctx, "requestMetadata", metas[i]);
        toulmin_spec *s[1] = {in_path("request-metadata", "requestMetadata")};
        expect_rule(tangostd_approve_is_urgent, ctx, s, 1, wants[i], false, "urgent");
        free_specs(s, 1);
        toulmin_map_context_destroy(ctx);
    }
}


void run_tests(void) {
    test_funcs();
    test_approver_spec();
    test_threshold_spec();
    test_build_approve_context();
    test_num_arg();
    test_non_finite();
    test_has_approval_role_inputs();
    test_is_above_level_inputs();
    test_is_budget_frozen_inputs();
    test_is_direct_manager_inputs();
    test_is_small_amount_inputs();
    test_is_under_budget_inputs();
    test_is_urgent_inputs();
    test_has_approval_role();
    test_is_above_level();
    test_is_budget_frozen();
    test_is_direct_manager();
    test_is_small_amount();
    test_is_under_budget();
    test_is_urgent();
}
