#define _POSIX_C_SOURCE 200809L
#include <tangostd/price.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "../../src/price/price_internal.h"
#include "test.h"

/* --- 시험 도우미 --- */

#define N(a) (sizeof(a) / sizeof((a)[0]))

static toulmin_spec *in_val(const char *name, toulmin_value *v) { return toulmin_in_spec_value(name, v); }
static toulmin_spec *in_str(const char *name, const char *s) { return toulmin_in_spec_value(name, toulmin_value_string(s)); }
static toulmin_spec *in_int(const char *name, int64_t i) { return toulmin_in_spec_value(name, toulmin_value_int(i)); }
static toulmin_spec *in_flt(const char *name, double f) { return toulmin_in_spec_value(name, toulmin_value_float(f)); }
static toulmin_spec *in_path(const char *name, const char *key) { return toulmin_in_spec_path(name, &key, 1); }
static toulmin_spec *in_disc(tangostd_price_discount_spec *d) {
    return toulmin_in_spec_value("discount", toulmin_value_ptr(TANGOSTD_PRICE_DISCOUNT_SPEC_TYPE, d, NULL));
}

static toulmin_context *new_ctx(void) {
    toulmin_context *ctx = toulmin_map_context_create();
    toulmin_map_context_set_value_destructor(ctx, (void (*)(void *))toulmin_value_release);
    return ctx;
}
static void ctx_set(toulmin_context *ctx, const char *key, toulmin_value *v) { ctx->set(ctx, key, v); }
static toulmin_value *coupons_value(tangostd_price_coupon_slice *s) {
    return toulmin_value_ptr(TANGOSTD_PRICE_COUPONS_TYPE, s, NULL);
}
static toulmin_value *promos_value(tangostd_price_promotion_slice *s) {
    return toulmin_value_ptr(TANGOSTD_PRICE_PROMOTIONS_TYPE, s, NULL);
}

/* InSpec만 놓는다(타입 Spec은 시험이 따로 놓는다) */
static void free_in_specs(toulmin_spec **s, size_t n) {
    for (size_t i = 0; i < n; i++)
        if (s[i] && toulmin_in_spec_name(s[i])) toulmin_spec_free(s[i]);
}

/* 근거가 가리키는 DiscountSpec(PTR이 아니면 NULL) */
static const tangostd_price_discount_spec *ev_discount(void *ev) {
    const char *t = toulmin_value_ptr_type(ev);
    return t && strcmp(t, TANGOSTD_PRICE_DISCOUNT_SPEC_TYPE) == 0 ? toulmin_value_ptr_data(ev) : NULL;
}

/* rule을 불러 verdict, 오류 근거 여부, (오류가 아니면) 근거 DiscountSpec을 본다. check_ev가 거짓이면 근거는 안 본다. */
static void expect_rule(toulmin_verdict_func fn, toulmin_context *ctx, toulmin_spec **s, size_t n, double want,
                        bool want_err, bool check_ev, const tangostd_price_discount_spec *want_ev, const char *label) {
    double v = 0;
    void *ev = NULL;
    toulmin_status st = fn(ctx, s, n, NULL, &v, &ev);
    bool is_err = ev && toulmin_value_kind_of(ev) == TOULMIN_VALUE_ERROR;
    bool ok = st == TOULMIN_OK && v == want && is_err == want_err;
    if (ok && check_ev && !is_err) ok = ev_discount(ev) == want_ev && (want_ev || ev == NULL);
    if (!ok)
        fprintf(stderr, "  case %s: got %g err=%d (%s)\n", label, v, is_err,
                is_err ? toulmin_error_message(toulmin_value_as_error(ev)) : "");
    ASSERT_TRUE(ok);
    toulmin_value_release(ev);
}

/* TestFuncs */
static void test_funcs(void) {
    toulmin_error *e = toulmin_registry_check(&tangostd_price_funcs, "src/price");
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    toulmin_error_free(e);
}

/* TestDiscountArg */
static void test_discount_arg(void) {
    tangostd_price_discount_spec *spec = tangostd_price_discount_spec_new("spec", 0, 0, 0, 0);
    tangostd_price_discount_spec *lit = tangostd_price_discount_spec_new("literal", 0, 0, 0, 0);
    tangostd_price_discount_spec *from_ctx = tangostd_price_discount_spec_new("ctx", 0, 0, 0, 0);
    toulmin_context *ctx = new_ctx();
    ctx_set(ctx, "discount", toulmin_value_ptr(TANGOSTD_PRICE_DISCOUNT_SPEC_TYPE, from_ctx, NULL));
    struct {
        const char *name;
        toulmin_spec *s[2];
        size_t n;
        const tangostd_price_discount_spec *want;
        bool want_err;
    } cases[] = {
        {"typed spec wins", {in_disc(lit), &spec->base}, 2, spec, false},
        {"discount input", {in_disc(lit)}, 1, lit, false},
        {"discount from ctx path", {in_path("discount", "discount")}, 1, from_ctx, false},
        {"missing", {NULL}, 0, NULL, true},
        {"wrong type", {in_str("discount", "SAVE30")}, 1, NULL, true},
        {"nil discount", {in_val("discount", toulmin_value_ptr(TANGOSTD_PRICE_DISCOUNT_SPEC_TYPE, NULL, NULL))}, 1, NULL,
         true},
    };
    for (size_t i = 0; i < N(cases); i++) {
        const tangostd_price_discount_spec *got = NULL;
        toulmin_error *err = tangostd__price_discount_arg(ctx, cases[i].s, cases[i].n, &got);
        bool ok = (err != NULL) == cases[i].want_err && got == cases[i].want;
        if (!ok) fprintf(stderr, "  case %s: err=%s\n", cases[i].name, err ? toulmin_error_message(err) : "nil");
        ASSERT_TRUE(ok);
        toulmin_error_free(err);
        free_in_specs(cases[i].s, cases[i].n);
    }
    /* nil 메시지는 Go와 같다 */
    toulmin_spec *nil_s[] = {in_val("discount", toulmin_value_ptr(TANGOSTD_PRICE_DISCOUNT_SPEC_TYPE, NULL, NULL))};
    const tangostd_price_discount_spec *got = NULL;
    toulmin_error *err = tangostd__price_discount_arg(ctx, nil_s, 1, &got);
    ASSERT_STR_EQ(err ? toulmin_error_message(err) : NULL, "price: input \"discount\" is nil");
    toulmin_error_free(err);
    free_in_specs(nil_s, 1);
    toulmin_map_context_destroy(ctx);
    tangostd_price_discount_spec_free(spec);
    tangostd_price_discount_spec_free(lit);
    tangostd_price_discount_spec_free(from_ctx);
}

/* TestNumArg */
static void test_num_arg(void) {
    struct {
        const char *name;
        toulmin_spec *s[1];
        size_t n;
        double want;
        bool want_err;
    } cases[] = {
        {"missing", {NULL}, 0, 0, true},
        {"float64", {in_flt("n", 9.99)}, 1, 9.99, false},
        {"int64", {in_int("n", 50)}, 1, 50, false},
        {"int", {in_int("n", 3)}, 1, 3, false},
        {"nil", {in_val("n", NULL)}, 1, 0, true},
        {"string", {in_str("n", "5")}, 1, 0, true},
        {"NaN", {in_flt("n", NAN)}, 1, 0, true},
        {"+Inf", {in_flt("n", INFINITY)}, 1, 0, true},
    };
    for (size_t i = 0; i < N(cases); i++) {
        toulmin_context *ctx = new_ctx();
        double got = -1;
        toulmin_error *err = tangostd__price_num_arg(ctx, cases[i].s, cases[i].n, "n", &got);
        bool ok = (err != NULL) == cases[i].want_err && got == cases[i].want;
        if (!ok) fprintf(stderr, "  case %s: got %g err=%s\n", cases[i].name, got, err ? toulmin_error_message(err) : "nil");
        ASSERT_TRUE(ok);
        toulmin_error_free(err);
        free_in_specs(cases[i].s, cases[i].n);
        toulmin_map_context_destroy(ctx);
    }
    /* 오류 메시지는 Go와 같다 */
    toulmin_context *ctx = new_ctx();
    toulmin_spec *s1[] = {in_str("n", "5")}, *s2[] = {in_flt("n", INFINITY)}, *s3[] = {in_flt("n", NAN)};
    double got;
    toulmin_error *e = tangostd__price_num_arg(ctx, s1, 1, "n", &got);
    ASSERT_STR_EQ(e ? toulmin_error_message(e) : NULL, "price: input \"n\": want a number, got string");
    toulmin_error_free(e);
    e = tangostd__price_num_arg(ctx, s2, 1, "n", &got);
    ASSERT_STR_EQ(e ? toulmin_error_message(e) : NULL, "price: input \"n\": +Inf is not a finite number");
    toulmin_error_free(e);
    e = tangostd__price_num_arg(ctx, s3, 1, "n", &got);
    ASSERT_STR_EQ(e ? toulmin_error_message(e) : NULL, "price: input \"n\": NaN is not a finite number");
    toulmin_error_free(e);
    free_in_specs(s1, 1);
    free_in_specs(s2, 1);
    free_in_specs(s3, 1);
    toulmin_map_context_destroy(ctx);
}

/* TestNonFinite */
static void test_non_finite(void) {
    toulmin_context *ctx = new_ctx();
    tangostd_price_discount_spec *disc = tangostd_price_discount_spec_new("SAVE", 0.1, 0, 0, 0);
    tangostd_price_coupon c[] = {{"SAVE", 100}};
    tangostd_price_coupon_slice coupons = {c, 1};
    struct {
        const char *name;
        toulmin_verdict_func rule;
        toulmin_spec *s[3];
        size_t n;
        double want;
    } cases[] = {
        {"IsBulkOrder +Inf", tangostd_price_is_bulk_order, {in_flt("quantity", INFINITY), in_int("min-quantity", 10)}, 2, -1},
        {"IsBulkOrder ok", tangostd_price_is_bulk_order, {in_int("quantity", 10), in_int("min-quantity", 10)}, 2, 1},
        {"HasCoupon NaN base price", tangostd_price_has_coupon,
         {in_disc(disc), in_flt("base-price", NAN), in_val("coupons", coupons_value(&coupons))}, 3, -1},
        {"HasCoupon +Inf base price", tangostd_price_has_coupon,
         {in_disc(disc), in_flt("base-price", INFINITY), in_val("coupons", coupons_value(&coupons))}, 3, -1},
        {"HasCoupon ok", tangostd_price_has_coupon,
         {in_disc(disc), in_flt("base-price", 200.0), in_val("coupons", coupons_value(&coupons))}, 3, 1},
    };
    for (size_t i = 0; i < N(cases); i++) {
        double v = 0;
        void *ev = NULL;
        cases[i].rule(ctx, cases[i].s, cases[i].n, NULL, &v, &ev);
        if (v != cases[i].want) fprintf(stderr, "  case %s: got %g\n", cases[i].name, v);
        ASSERT_TRUE(v == cases[i].want);
        toulmin_value_release(ev);
        free_in_specs(cases[i].s, cases[i].n);
    }
    tangostd_price_discount_spec_free(disc);
    toulmin_map_context_destroy(ctx);
}

/* --- Pricer --- */

typedef struct graph_fixture {
    toulmin_graph *g;
    toulmin_spec *owned[8];
    size_t n_owned;
    tangostd_price_discount_spec *discs[4];
    size_t n_discs;
    tangostd_price_member_spec *member;
} graph_fixture;

static toulmin_spec *own(graph_fixture *f, toulmin_spec *s) {
    f->owned[f->n_owned++] = s;
    return s;
}
static tangostd_price_discount_spec *disc(graph_fixture *f, const char *name, double rate, double fixed, double min,
                                          double max) {
    tangostd_price_discount_spec *d = tangostd_price_discount_spec_new(name, rate, fixed, min, max);
    f->discs[f->n_discs++] = d;
    return d;
}
static void fixture_init(graph_fixture *f, const char *name) {
    memset(f, 0, sizeof *f);
    f->g = toulmin_graph_create(name);
    toulmin_graph_set_evidence_destructor(f->g, (void (*)(void *))toulmin_value_release);
}
static void fixture_free(graph_fixture *f) {
    toulmin_graph_destroy(f->g);
    for (size_t i = 0; i < f->n_owned; i++) toulmin_spec_free(f->owned[i]);
    for (size_t i = 0; i < f->n_discs; i++) tangostd_price_discount_spec_free(f->discs[i]);
    tangostd_price_member_spec_free(f->member);
}
/* g.Rule(HasCoupon).With(base-price←basePrice).With(coupons←coupons).With(d) */
static void add_has_coupon(graph_fixture *f, tangostd_price_discount_spec *d) {
    toulmin_rule *r = toulmin_graph_rule_verdict(f->g, tangostd_price_has_coupon, NULL);
    toulmin_rule_with(r, own(f, in_path("base-price", "basePrice")));
    toulmin_rule_with(r, own(f, in_path("coupons", "coupons")));
    toulmin_rule_with(r, &d->base);
}
static void add_has_active_promotion(graph_fixture *f, tangostd_price_discount_spec *d) {
    toulmin_rule *r = toulmin_graph_rule_verdict(f->g, tangostd_price_has_active_promotion, NULL);
    toulmin_rule_with(r, own(f, in_path("promotions", "promotions")));
    toulmin_rule_with(r, &d->base);
}
static void add_is_member_level(graph_fixture *f, const char *level, tangostd_price_discount_spec *d) {
    f->member = tangostd_price_member_spec_new(level, d);
    toulmin_rule *r = toulmin_graph_rule_verdict(f->g, tangostd_price_is_member_level, NULL);
    toulmin_rule_with(r, own(f, in_path("membership", "membership")));
    toulmin_rule_with(r, &f->member->base);
}

/* 결과를 놓고 할인 합계를 돌려준다(오류면 NAN). n_applied에 적용 수. */
static double evaluate(graph_fixture *f, const tangostd_price_discount_spec *cap, const tangostd_price_purchase_request *req,
                       const tangostd_price_price_context *pc, size_t *n_applied, double *final_price) {
    tangostd_price_pricer *p = tangostd_price_new_pricer(f->g, cap);
    tangostd_price_price_result *r = NULL;
    toulmin_error *err = tangostd_price_pricer_evaluate(p, req, pc, &r);
    double total = NAN;
    if (err) {
        fprintf(stderr, "  unexpected error: %s\n", toulmin_error_message(err));
        toulmin_error_free(err);
    } else {
        total = r->total_discount;
        if (n_applied) *n_applied = r->n_applied_discounts;
        if (final_price) *final_price = r->final_price;
    }
    tangostd_price_price_result_free(r);
    tangostd_price_pricer_free(p);
    return total;
}

/* TestPricerEvaluateClampedToBasePriceCase */
static void test_pricer_evaluate_clamped_to_base_price_case(void) {
    graph_fixture f;
    fixture_init(&f, "test:overbase");
    add_has_coupon(&f, disc(&f, "A", 0, 80000, 0, 0));
    add_has_active_promotion(&f, disc(&f, "bf", 0, 80000, 0, 0));
    tangostd_price_coupon c[] = {{"A", 0}};
    tangostd_price_promotion pr[] = {{"bf", true}};
    tangostd_price_purchase_request req = {.base_price = 100000};
    tangostd_price_price_context pc = {.coupons = {c, 1}, .promotions = {pr, 1}};
    double final_price = -1;
    double total = evaluate(&f, NULL, &req, &pc, NULL, &final_price);
    ASSERT_TRUE(total == req.base_price);
    ASSERT_TRUE(final_price == 0);
    fixture_free(&f);
}

static toulmin_status cycle_a(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data,
                              double *out_verdict, void **out_evidence) {
    (void)ctx, (void)specs, (void)n_specs, (void)user_data;
    *out_verdict = 1;
    *out_evidence = NULL;
    return TOULMIN_OK;
}
static toulmin_status cycle_b(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data,
                              double *out_verdict, void **out_evidence) {
    return cycle_a(ctx, specs, n_specs, user_data, out_verdict, out_evidence);
}

/* TestPricerEvaluateGraphErrorCase */
static void test_pricer_evaluate_graph_error_case(void) {
    graph_fixture f;
    fixture_init(&f, "test:cycle");
    toulmin_rule *ca = toulmin_graph_rule_verdict(f.g, cycle_a, NULL);
    toulmin_rule *cb = toulmin_graph_counter_verdict(f.g, cycle_b, NULL);
    toulmin_rule_attacks(cb, ca);
    toulmin_rule_attacks(ca, cb);
    tangostd_price_pricer *p = tangostd_price_new_pricer(f.g, NULL);
    tangostd_price_purchase_request req = {.base_price = 100000};
    tangostd_price_price_context pc = {0};
    tangostd_price_price_result *r = (void *)1;
    toulmin_error *err = tangostd_price_pricer_evaluate(p, &req, &pc, &r);
    ASSERT_NOT_NULL(err);
    ASSERT_NULL(r);
    toulmin_error_free(err);
    tangostd_price_pricer_free(p);
    fixture_free(&f);
}

/* TestPricerEvaluateNilDiscountEvidenceCase */
static void test_pricer_evaluate_nil_discount_evidence_case(void) {
    graph_fixture f;
    fixture_init(&f, "test:nildiscount");
    add_is_member_level(&f, "basic", NULL);
    tangostd_price_purchase_request req = {.base_price = 100000};
    tangostd_price_price_context pc = {.membership = "basic"};
    size_t n = 99;
    double total = evaluate(&f, NULL, &req, &pc, &n, NULL);
    ASSERT_TRUE(n == 0);
    ASSERT_TRUE(total == 0);
    fixture_free(&f);
}

static toulmin_status non_discount_rule(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                        void *user_data, double *out_verdict, void **out_evidence) {
    (void)ctx, (void)specs, (void)n_specs, (void)user_data;
    *out_verdict = 1;
    *out_evidence = toulmin_value_string("not-a-discount-spec");
    return TOULMIN_OK;
}

/* TestPricerEvaluateNonDiscountEvidenceCase */
static void test_pricer_evaluate_non_discount_evidence_case(void) {
    graph_fixture f;
    fixture_init(&f, "test:nondiscount");
    toulmin_graph_rule_verdict(f.g, non_discount_rule, NULL);
    tangostd_price_purchase_request req = {.base_price = 100000};
    tangostd_price_price_context pc = {0};
    size_t n = 99;
    double total = evaluate(&f, NULL, &req, &pc, &n, NULL);
    ASSERT_TRUE(n == 0);
    ASSERT_TRUE(total == 0);
    fixture_free(&f);
}

/* TestPricerEvaluateTotalCapMaxNotPositiveCase */
static void test_pricer_evaluate_total_cap_max_not_positive_case(void) {
    graph_fixture f;
    fixture_init(&f, "test:capzero");
    add_has_coupon(&f, disc(&f, "A", 0.2, 0, 0, 0));
    tangostd_price_discount_spec *cap = disc(&f, "", 0, 0, 0, 0);
    tangostd_price_coupon c[] = {{"A", 0}};
    tangostd_price_purchase_request req = {.base_price = 100000};
    tangostd_price_price_context pc = {.coupons = {c, 1}};
    ASSERT_NEAR(evaluate(&f, cap, &req, &pc, NULL, NULL), 20000, 0.01);
    fixture_free(&f);
}

/* TestPricerEvaluateTotalCapNotExceededCase */
static void test_pricer_evaluate_total_cap_not_exceeded_case(void) {
    graph_fixture f;
    fixture_init(&f, "test:capnotexceeded");
    add_has_coupon(&f, disc(&f, "A", 0.1, 0, 0, 0));
    tangostd_price_discount_spec *cap = disc(&f, "", 0, 0, 0, 50000);
    tangostd_price_coupon c[] = {{"A", 0}};
    tangostd_price_purchase_request req = {.base_price = 100000};
    tangostd_price_price_context pc = {.coupons = {c, 1}};
    ASSERT_NEAR(evaluate(&f, cap, &req, &pc, NULL, NULL), 10000, 0.01);
    fixture_free(&f);
}

/* TestPricer_AppliedDiscountsList */
static void test_pricer_applied_discounts_list(void) {
    graph_fixture f;
    fixture_init(&f, "test:list");
    add_has_coupon(&f, disc(&f, "A", 0.1, 0, 0, 0));
    add_is_member_level(&f, "basic", disc(&f, "basic", 0.05, 0, 0, 0));
    tangostd_price_coupon c[] = {{"A", 0}};
    tangostd_price_purchase_request req = {.base_price = 100000};
    /* testUser{Membership: "basic"} */
    toulmin_value *user = toulmin_value_map();
    toulmin_value_map_set(user, "Membership", toulmin_value_string("basic"));
    tangostd_price_price_context pc = {.user = user, .membership = "basic", .coupons = {c, 1}};
    size_t n = 0;
    evaluate(&f, NULL, &req, &pc, &n, NULL);
    ASSERT_TRUE(n == 2);
    toulmin_value_release(user);
    fixture_free(&f);
}

/* TestPricer_FixedDiscount */
static void test_pricer_fixed_discount(void) {
    graph_fixture f;
    fixture_init(&f, "test:fixed");
    add_has_active_promotion(&f, disc(&f, "bf", 0, 5000, 0, 0));
    tangostd_price_promotion pr[] = {{"bf", true}};
    tangostd_price_purchase_request req = {.base_price = 100000};
    tangostd_price_price_context pc = {.promotions = {pr, 1}};
    ASSERT_NEAR(evaluate(&f, NULL, &req, &pc, NULL, NULL), 5000, 0.01);
    fixture_free(&f);
}

/* TestPricer_NoDiscount */
static void test_pricer_no_discount(void) {
    graph_fixture f;
    fixture_init(&f, "test:none");
    add_has_coupon(&f, disc(&f, "X", 0.1, 0, 0, 0));
    tangostd_price_purchase_request req = {.base_price = 100000};
    tangostd_price_price_context pc = {0};
    ASSERT_TRUE(evaluate(&f, NULL, &req, &pc, NULL, NULL) == 0);
    fixture_free(&f);
}

/* TestPricer_RateDiscount */
static void test_pricer_rate_discount(void) {
    graph_fixture f;
    fixture_init(&f, "test:rate");
    add_has_coupon(&f, disc(&f, "SAVE30", 0.3, 0, 0, 0));
    tangostd_price_coupon c[] = {{"SAVE30", 0}};
    tangostd_price_purchase_request req = {.base_price = 100000};
    tangostd_price_price_context pc = {.coupons = {c, 1}};
    ASSERT_NEAR(evaluate(&f, NULL, &req, &pc, NULL, NULL), 30000, 0.01);
    fixture_free(&f);
}

/* TestPricer_RateWithMax */
static void test_pricer_rate_with_max(void) {
    graph_fixture f;
    fixture_init(&f, "test:max");
    add_has_coupon(&f, disc(&f, "BIG", 0.5, 0, 0, 30000));
    tangostd_price_coupon c[] = {{"BIG", 0}};
    tangostd_price_purchase_request req = {.base_price = 100000};
    tangostd_price_price_context pc = {.coupons = {c, 1}};
    ASSERT_NEAR(evaluate(&f, NULL, &req, &pc, NULL, NULL), 30000, 0.01);
    fixture_free(&f);
}

/* TestPricer_TotalCap */
static void test_pricer_total_cap(void) {
    graph_fixture f;
    fixture_init(&f, "test:totalcap");
    add_has_coupon(&f, disc(&f, "A", 0.2, 0, 0, 0));
    add_is_member_level(&f, "basic", disc(&f, "basic", 0.1, 0, 0, 0));
    tangostd_price_discount_spec *cap = disc(&f, "", 0, 0, 0, 25000);
    tangostd_price_coupon c[] = {{"A", 0}};
    tangostd_price_purchase_request req = {.base_price = 100000};
    toulmin_value *user = toulmin_value_map();
    toulmin_value_map_set(user, "Membership", toulmin_value_string("basic"));
    tangostd_price_price_context pc = {.user = user, .membership = "basic", .coupons = {c, 1}};
    ASSERT_NEAR(evaluate(&f, cap, &req, &pc, NULL, NULL), 25000, 0.01);
    toulmin_value_release(user);
    fixture_free(&f);
}

/* TestNewPricer */
static void test_new_pricer(void) {
    /* basic construction */
    toulmin_graph *g = toulmin_graph_create("test:new-pricer");
    tangostd_price_discount_spec *cap = tangostd_price_discount_spec_new("", 0.5, 0, 0, 0);
    tangostd_price_pricer *p = tangostd_price_new_pricer(g, cap);
    ASSERT_NOT_NULL(p);
    if (p) {
        ASSERT_PTR_EQ(p->graph, g);
        ASSERT_PTR_EQ(p->total_cap, cap);
    }
    tangostd_price_pricer_free(p);
    tangostd_price_discount_spec_free(cap);
    toulmin_graph_destroy(g);
    /* nil total cap */
    g = toulmin_graph_create("test:new-pricer-nil");
    p = tangostd_price_new_pricer(g, NULL);
    ASSERT_NOT_NULL(p);
    if (p) ASSERT_NULL(p->total_cap);
    tangostd_price_pricer_free(p);
    toulmin_graph_destroy(g);
}

/* --- rule 입력 표 --- */

/* TestHasActivePromotionInputs */
static void test_has_active_promotion_inputs(void) {
    tangostd_price_discount_spec *db = tangostd_price_discount_spec_new("blackfriday", 0, 5000, 0, 0);
    tangostd_price_discount_spec *summer = tangostd_price_discount_spec_new("summer", 0, 0, 0, 0);
    tangostd_price_promotion pr[] = {{"summer", false}, {"blackfriday", true}};
    tangostd_price_promotion_slice promos = {pr, 2};
    toulmin_context *ctx = new_ctx();
    ctx_set(ctx, "promotions", promos_value(&promos));
    struct {
        const char *name;
        toulmin_spec *s[2];
        size_t n;
        double want;
        const tangostd_price_discount_spec *want_ev;
        bool want_err;
    } cases[] = {
        {"typed spec active", {in_path("promotions", "promotions"), &db->base}, 2, 1, db, false},
        {"discount input active", {in_path("promotions", "promotions"), in_disc(db)}, 2, 1, db, false},
        {"not active", {in_path("promotions", "promotions"), &summer->base}, 2, -1, NULL, false},
        {"missing discount", {in_path("promotions", "promotions")}, 1, -1, NULL, true},
        {"missing promotions", {&db->base}, 1, -1, NULL, true},
    };
    for (size_t i = 0; i < N(cases); i++) {
        expect_rule(tangostd_price_has_active_promotion, ctx, cases[i].s, cases[i].n, cases[i].want, cases[i].want_err,
                    true, cases[i].want_ev, cases[i].name);
        free_in_specs(cases[i].s, cases[i].n);
    }
    toulmin_map_context_destroy(ctx);
    tangostd_price_discount_spec_free(db);
    tangostd_price_discount_spec_free(summer);
}

/* TestHasCouponInputs */
static void test_has_coupon_inputs(void) {
    tangostd_price_discount_spec *db = tangostd_price_discount_spec_new("SAVE30", 0.3, 0, 0, 0);
    tangostd_price_coupon c[] = {{"SAVE30", 5000}};
    tangostd_price_coupon_slice coupons = {c, 1};
    toulmin_context *ctx = new_ctx();
    ctx_set(ctx, "basePrice", toulmin_value_float(10000.0));
    ctx_set(ctx, "coupons", coupons_value(&coupons));
    struct {
        const char *name;
        toulmin_spec *s[3];
        size_t n;
        double want;
        const tangostd_price_discount_spec *want_ev;
        bool want_err;
    } cases[] = {
        {"typed spec meets min", {in_path("base-price", "basePrice"), in_path("coupons", "coupons"), &db->base}, 3, 1, db,
         false},
        {"discount input meets min", {in_path("base-price", "basePrice"), in_path("coupons", "coupons"), in_disc(db)}, 3, 1,
         db, false},
        {"under min", {in_int("base-price", 3000), in_path("coupons", "coupons"), &db->base}, 3, -1, NULL, false},
        {"missing discount", {in_path("base-price", "basePrice"), in_path("coupons", "coupons")}, 2, -1, NULL, true},
        {"missing base-price", {in_path("coupons", "coupons"), &db->base}, 2, -1, NULL, true},
        {"missing coupons", {in_path("base-price", "basePrice"), &db->base}, 2, -1, NULL, true},
    };
    for (size_t i = 0; i < N(cases); i++) {
        expect_rule(tangostd_price_has_coupon, ctx, cases[i].s, cases[i].n, cases[i].want, cases[i].want_err, true,
                    cases[i].want_ev, cases[i].name);
        free_in_specs(cases[i].s, cases[i].n);
    }
    toulmin_map_context_destroy(ctx);
    tangostd_price_discount_spec_free(db);
}

static toulmin_value *meta_map(const char *key, toulmin_value *v) {
    toulmin_value *m = toulmin_value_map();
    if (key) toulmin_value_map_set(m, key, v);
    return m;
}

/* TestIsAlreadyDiscountedInputs */
static void test_is_already_discounted_inputs(void) {
    toulmin_context *ctx = new_ctx();
    ctx_set(ctx, "requestMetadata", meta_map("discounted", toulmin_value_bool(true)));
    struct {
        const char *name;
        toulmin_spec *s[1];
        size_t n;
        double want;
        bool want_err;
    } cases[] = {
        {"discounted from ctx path", {in_path("request-metadata", "requestMetadata")}, 1, 1, false},
        {"no key", {in_val("request-metadata", meta_map(NULL, NULL))}, 1, -1, false},
        /* Go의 typed nil 맵은 C에 없다: nil 값은 입력 오류(-1은 같다) */
        {"nil map", {in_val("request-metadata", NULL)}, 1, -1, true},
        {"non-bool value", {in_val("request-metadata", meta_map("discounted", toulmin_value_string("yes")))}, 1, -1, false},
        {"missing", {NULL}, 0, -1, true},
        {"wrong type", {in_str("request-metadata", "not-a-map")}, 1, -1, true},
    };
    for (size_t i = 0; i < N(cases); i++) {
        expect_rule(tangostd_price_is_already_discounted, ctx, cases[i].s, cases[i].n, cases[i].want, cases[i].want_err,
                    false, NULL, cases[i].name);
        free_in_specs(cases[i].s, cases[i].n);
    }
    toulmin_map_context_destroy(ctx);
}

/* TestIsBulkOrderInputs */
static void test_is_bulk_order_inputs(void) {
    tangostd_price_bulk_order_spec *b10 = tangostd_price_bulk_order_spec_new(10);
    tangostd_price_bulk_order_spec *b50 = tangostd_price_bulk_order_spec_new(50);
    tangostd_price_bulk_order_spec *b51 = tangostd_price_bulk_order_spec_new(51);
    tangostd_price_bulk_order_spec *b100 = tangostd_price_bulk_order_spec_new(100);
    toulmin_context *ctx = new_ctx();
    ctx_set(ctx, "quantity", toulmin_value_int(100));
    struct {
        const char *name;
        toulmin_spec *s[2];
        size_t n;
        double want;
        bool want_err;
    } cases[] = {
        {"missing quantity", {&b10->base}, 1, -1, true},
        {"non-numeric quantity", {in_str("quantity", "many"), &b10->base}, 2, -1, true},
        {"spec above", {in_int("quantity", 50), &b10->base}, 2, 1, false},
        {"spec equal", {in_int("quantity", 50), &b50->base}, 2, 1, false},
        {"spec below", {in_int("quantity", 50), &b51->base}, 2, -1, false},
        {"min-quantity input above", {in_int("quantity", 50), in_int("min-quantity", 50)}, 2, 1, false},
        {"min-quantity input below", {in_int("quantity", 50), in_int("min-quantity", 100)}, 2, -1, false},
        {"min-quantity input missing", {in_int("quantity", 50)}, 1, -1, true},
        {"quantity int from ctx path", {in_path("quantity", "quantity"), &b100->base}, 2, 1, false},
    };
    for (size_t i = 0; i < N(cases); i++) {
        expect_rule(tangostd_price_is_bulk_order, ctx, cases[i].s, cases[i].n, cases[i].want, cases[i].want_err, false,
                    NULL, cases[i].name);
        free_in_specs(cases[i].s, cases[i].n);
    }
    toulmin_map_context_destroy(ctx);
    tangostd_price_bulk_order_spec_free(b10);
    tangostd_price_bulk_order_spec_free(b50);
    tangostd_price_bulk_order_spec_free(b51);
    tangostd_price_bulk_order_spec_free(b100);
}

/* TestIsMemberLevelInputs */
static void test_is_member_level_inputs(void) {
    tangostd_price_discount_spec *db = tangostd_price_discount_spec_new("gold", 0.1, 0, 0, 0);
    tangostd_price_member_spec *mgold = tangostd_price_member_spec_new("gold", db);
    tangostd_price_member_spec *mvip = tangostd_price_member_spec_new("vip", db);
    toulmin_context *ctx = new_ctx();
    ctx_set(ctx, "membership", toulmin_value_string("gold"));
    struct {
        const char *name;
        toulmin_spec *s[3];
        size_t n;
        double want;
        const tangostd_price_discount_spec *want_ev;
        bool want_err;
    } cases[] = {
        {"missing membership", {&mgold->base}, 1, -1, NULL, true},
        {"spec match", {in_path("membership", "membership"), &mgold->base}, 2, 1, db, false},
        {"spec mismatch", {in_path("membership", "membership"), &mvip->base}, 2, -1, NULL, false},
        {"empty membership", {in_str("membership", ""), in_str("level", "")}, 2, -1, NULL, false},
        {"level input with discount", {in_path("membership", "membership"), in_str("level", "gold"), in_disc(db)}, 3, 1, db,
         false},
        /* Go는 typed nil *DiscountSpec 근거, C는 NULL */
        {"level input without discount", {in_path("membership", "membership"), in_str("level", "gold")}, 2, 1, NULL, false},
        {"level input missing", {in_path("membership", "membership")}, 1, -1, NULL, true},
        {"discount wrong type", {in_path("membership", "membership"), in_str("level", "gold"), in_str("discount", "gold")},
         3, -1, NULL, true},
    };
    for (size_t i = 0; i < N(cases); i++) {
        expect_rule(tangostd_price_is_member_level, ctx, cases[i].s, cases[i].n, cases[i].want, cases[i].want_err, true,
                    cases[i].want_ev, cases[i].name);
        free_in_specs(cases[i].s, cases[i].n);
    }
    toulmin_map_context_destroy(ctx);
    tangostd_price_member_spec_free(mgold);
    tangostd_price_member_spec_free(mvip);
    tangostd_price_discount_spec_free(db);
}

/* TestBuildPriceContext */
static void test_build_price_context(void) {
    toulmin_value *req_meta = meta_map("reqKey", toulmin_value_string("reqVal"));
    toulmin_value *pc_meta = meta_map("pcKey", toulmin_value_string("pcVal"));
    toulmin_value *user = toulmin_value_string("alice");
    tangostd_price_coupon c[] = {{"SAVE10", 0}};
    tangostd_price_promotion pr[] = {{"summer", false}};
    tangostd_price_purchase_request req = {"p-1", 3, 9.99, req_meta};
    tangostd_price_price_context pc = {user, "gold", {c, 1}, {pr, 1}, pc_meta};
    toulmin_context *ctx = tangostd__price_build_price_context(&req, &pc);
    ASSERT_NOT_NULL(ctx);
    if (!ctx) return;
    toulmin_value *v = ctx->get(ctx, "productID");
    ASSERT_STR_EQ(toulmin_value_as_string(v, NULL), "p-1");
    v = ctx->get(ctx, "quantity");
    ASSERT_TRUE(toulmin_value_kind_of(v) == TOULMIN_VALUE_INT && toulmin_value_as_int(v) == 3);
    v = ctx->get(ctx, "basePrice");
    ASSERT_TRUE(toulmin_value_kind_of(v) == TOULMIN_VALUE_FLOAT && toulmin_value_as_float(v) == 9.99);
    v = ctx->get(ctx, "user");
    ASSERT_STR_EQ(toulmin_value_as_string(v, NULL), "alice");
    v = ctx->get(ctx, "membership");
    ASSERT_STR_EQ(toulmin_value_as_string(v, NULL), "gold");
    toulmin_value *x = NULL;
    v = ctx->get(ctx, "requestMetadata");
    ASSERT_TRUE(toulmin_value_map_get(v, "reqKey", &x) && tangostd_test_str_eq(toulmin_value_as_string(x, NULL), "reqVal"));
    v = ctx->get(ctx, "coupons");
    const tangostd_price_coupon_slice *cs =
        tangostd_test_str_eq(toulmin_value_ptr_type(v), TANGOSTD_PRICE_COUPONS_TYPE) ? toulmin_value_ptr_data(v) : NULL;
    ASSERT_TRUE(cs && cs->len == 1 && strcmp(cs->items[0].code, "SAVE10") == 0);
    v = ctx->get(ctx, "promotions");
    const tangostd_price_promotion_slice *ps =
        tangostd_test_str_eq(toulmin_value_ptr_type(v), TANGOSTD_PRICE_PROMOTIONS_TYPE) ? toulmin_value_ptr_data(v) : NULL;
    ASSERT_TRUE(ps && ps->len == 1 && strcmp(ps->items[0].name, "summer") == 0);
    v = ctx->get(ctx, "metadata");
    ASSERT_TRUE(toulmin_value_map_get(v, "pcKey", &x) && tangostd_test_str_eq(toulmin_value_as_string(x, NULL), "pcVal"));
    toulmin_map_context_destroy(ctx);
    toulmin_value_release(req_meta);
    toulmin_value_release(pc_meta);
    toulmin_value_release(user);
}

/* TestBulkOrderSpec_SpecName / TestDiscountSpec_SpecName / TestMemberSpec_SpecName */
static void test_spec_names(void) {
    tangostd_price_bulk_order_spec *b = tangostd_price_bulk_order_spec_new(0);
    tangostd_price_discount_spec *d = tangostd_price_discount_spec_new(NULL, 0, 0, 0, 0);
    tangostd_price_member_spec *m = tangostd_price_member_spec_new(NULL, NULL);
    ASSERT_STR_EQ(tangostd_price_bulk_order_spec_spec_name(b), "BulkOrderSpec");
    ASSERT_STR_EQ(tangostd_price_discount_spec_spec_name(d), "DiscountSpec");
    ASSERT_STR_EQ(tangostd_price_member_spec_spec_name(m), "MemberSpec");
    ASSERT_STR_EQ(b->base.name(&b->base), "BulkOrderSpec");
    ASSERT_STR_EQ(d->base.name(&d->base), "DiscountSpec");
    ASSERT_STR_EQ(m->base.name(&m->base), "MemberSpec");
    tangostd_price_bulk_order_spec_free(b);
    tangostd_price_discount_spec_free(d);
    tangostd_price_member_spec_free(m);
}

static bool validate_fails(toulmin_error *e) {
    bool failed = e != NULL;
    toulmin_error_free(e);
    return failed;
}

/* TestBulkOrderSpec_Validate */
static void test_bulk_order_spec_validate(void) {
    tangostd_price_bulk_order_spec *z = tangostd_price_bulk_order_spec_new(0);
    tangostd_price_bulk_order_spec *neg = tangostd_price_bulk_order_spec_new(-1);
    tangostd_price_bulk_order_spec *ok = tangostd_price_bulk_order_spec_new(5);
    ASSERT_TRUE(validate_fails(tangostd_price_bulk_order_spec_validate(z)));
    ASSERT_TRUE(validate_fails(tangostd_price_bulk_order_spec_validate(neg)));
    ASSERT_FALSE(validate_fails(tangostd_price_bulk_order_spec_validate(ok)));
    toulmin_error *e = tangostd_price_bulk_order_spec_validate(neg);
    ASSERT_STR_EQ(e ? toulmin_error_message(e) : NULL, "BulkOrderSpec: MinQuantity must be positive, got -1");
    toulmin_error_free(e);
    ASSERT_TRUE(z->base.validate(&z->base) != TOULMIN_OK);
    ASSERT_TRUE(ok->base.validate(&ok->base) == TOULMIN_OK);
    tangostd_price_bulk_order_spec_free(z);
    tangostd_price_bulk_order_spec_free(neg);
    tangostd_price_bulk_order_spec_free(ok);
}

/* TestDiscountSpec_Validate */
static void test_discount_spec_validate(void) {
    tangostd_price_discount_spec *lo = tangostd_price_discount_spec_new("", -0.1, 0, 0, 0);
    tangostd_price_discount_spec *hi = tangostd_price_discount_spec_new("", 1.1, 0, 0, 0);
    tangostd_price_discount_spec *neg = tangostd_price_discount_spec_new("", 0.5, -1, 0, 0);
    tangostd_price_discount_spec *ok = tangostd_price_discount_spec_new("", 0.5, 5, 0, 0);
    ASSERT_TRUE(validate_fails(tangostd_price_discount_spec_validate(lo)));
    ASSERT_TRUE(validate_fails(tangostd_price_discount_spec_validate(hi)));
    ASSERT_TRUE(validate_fails(tangostd_price_discount_spec_validate(neg)));
    ASSERT_FALSE(validate_fails(tangostd_price_discount_spec_validate(ok)));
    toulmin_error *e = tangostd_price_discount_spec_validate(hi);
    ASSERT_STR_EQ(e ? toulmin_error_message(e) : NULL, "DiscountSpec: Rate must be between 0 and 1, got 1.100000");
    toulmin_error_free(e);
    e = tangostd_price_discount_spec_validate(neg);
    ASSERT_STR_EQ(e ? toulmin_error_message(e) : NULL, "DiscountSpec: Fixed must be non-negative, got -1.000000");
    toulmin_error_free(e);
    ASSERT_TRUE(hi->base.validate(&hi->base) != TOULMIN_OK);
    ASSERT_TRUE(ok->base.validate(&ok->base) == TOULMIN_OK);
    tangostd_price_discount_spec_free(lo);
    tangostd_price_discount_spec_free(hi);
    tangostd_price_discount_spec_free(neg);
    tangostd_price_discount_spec_free(ok);
}

/* TestMemberSpec_Validate */
static void test_member_spec_validate(void) {
    tangostd_price_member_spec *empty = tangostd_price_member_spec_new("", NULL);
    tangostd_price_member_spec *gold = tangostd_price_member_spec_new("gold", NULL);
    toulmin_error *e = tangostd_price_member_spec_validate(empty);
    ASSERT_STR_EQ(e ? toulmin_error_message(e) : NULL, "MemberSpec: Level must not be empty");
    toulmin_error_free(e);
    ASSERT_FALSE(validate_fails(tangostd_price_member_spec_validate(gold)));
    tangostd_price_member_spec_free(empty);
    tangostd_price_member_spec_free(gold);
}

/* 규칙 ID용 정체성(Go SpecName + json.Marshal) */
static void test_spec_ids(void) {
    tangostd_price_discount_spec *d = tangostd_price_discount_spec_new("A", 0.1, 0, 0, 30000);
    tangostd_price_member_spec *m = tangostd_price_member_spec_new("basic", d);
    tangostd_price_member_spec *mn = tangostd_price_member_spec_new("basic", NULL);
    tangostd_price_bulk_order_spec *b = tangostd_price_bulk_order_spec_new(50);
    ASSERT_STR_EQ(d->base.id(&d->base), "DiscountSpec{\"Name\":\"A\",\"Rate\":0.1,\"Fixed\":0,\"Min\":0,\"Max\":30000}");
    const char *first = d->base.id(&d->base);
    ASSERT_PTR_EQ(d->base.id(&d->base), first); /* 같은 내용이면 같은 포인터 */
    ASSERT_STR_EQ(m->base.id(&m->base), "MemberSpec{\"Level\":\"basic\",\"Discount\":{\"Name\":\"A\",\"Rate\":0.1,"
                                        "\"Fixed\":0,\"Min\":0,\"Max\":30000}}");
    ASSERT_STR_EQ(mn->base.id(&mn->base), "MemberSpec{\"Level\":\"basic\",\"Discount\":null}");
    ASSERT_STR_EQ(b->base.id(&b->base), "BulkOrderSpec{\"MinQuantity\":50}");
    tangostd_price_member_spec_free(m);
    tangostd_price_member_spec_free(mn);
    tangostd_price_bulk_order_spec_free(b);
    tangostd_price_discount_spec_free(d);
}

/* TestCalcDiscount */
static void test_calc_discount(void) {
    struct {
        const char *name;
        double base, rate, fixed, min, max, want;
    } cases[] = {
        {"no min no max", 100, 0.1, 5, 0, 0, 15},
        {"min set but not triggered", 100, 0.5, 0, 10, 0, 50},
        {"min set and triggered", 100, 0.01, 0, 10, 0, 10},
        {"max set but not triggered", 100, 0.1, 0, 0, 50, 10},
        {"max set and triggered", 100, 0.9, 0, 0, 20, 20},
        {"min and max set neither triggered", 100, 0.2, 0, 5, 50, 20},
    };
    for (size_t i = 0; i < N(cases); i++) {
        tangostd_price_discount_spec *s =
            tangostd_price_discount_spec_new("", cases[i].rate, cases[i].fixed, cases[i].min, cases[i].max);
        double got = tangostd__price_calc_discount(cases[i].base, s);
        if (got != cases[i].want) fprintf(stderr, "  case %s: got %g\n", cases[i].name, got);
        ASSERT_TRUE(got == cases[i].want);
        tangostd_price_discount_spec_free(s);
    }
}

/* TestHasActivePromotion_Branches */
static void test_has_active_promotion_branches(void) {
    tangostd_price_discount_spec *db = tangostd_price_discount_spec_new("blackfriday", 0, 5000, 0, 0);
    tangostd_price_promotion pr[] = {{"blackfriday", true}};
    tangostd_price_promotion_slice promos = {pr, 1};
    /* no discount spec or input */
    toulmin_context *ctx = new_ctx();
    ctx_set(ctx, "promotions", promos_value(&promos));
    toulmin_spec *s1[] = {in_path("promotions", "promotions")};
    expect_rule(tangostd_price_has_active_promotion, ctx, s1, 1, -1, true, false, NULL, "no discount spec or input");
    toulmin_map_context_destroy(ctx);
    /* promotions wrong type */
    ctx = new_ctx();
    ctx_set(ctx, "promotions", toulmin_value_string("not-a-slice"));
    toulmin_spec *s2[] = {s1[0], &db->base};
    expect_rule(tangostd_price_has_active_promotion, ctx, s2, 2, -1, true, false, NULL, "promotions wrong type");
    toulmin_map_context_destroy(ctx);
    /* promotions unset */
    ctx = new_ctx();
    expect_rule(tangostd_price_has_active_promotion, ctx, s2, 2, -1, true, false, NULL, "promotions unset");
    toulmin_map_context_destroy(ctx);
    free_in_specs(s1, 1);
    tangostd_price_discount_spec_free(db);
}

/* TestHasActivePromotion */
static void test_has_active_promotion(void) {
    tangostd_price_discount_spec *db = tangostd_price_discount_spec_new("blackfriday", 0, 5000, 0, 0);
    toulmin_spec *s[] = {in_path("promotions", "promotions"), &db->base};
    tangostd_price_promotion active[] = {{"blackfriday", true}}, inactive[] = {{"blackfriday", false}},
                             wrong[] = {{"summer", true}};
    struct {
        const char *name;
        tangostd_price_promotion_slice promos;
        double want;
    } cases[] = {
        {"active", {active, 1}, 1},
        {"inactive", {inactive, 1}, -1},
        {"wrong name", {wrong, 1}, -1},
        {"no promos", {NULL, 0}, -1},
    };
    for (size_t i = 0; i < N(cases); i++) {
        toulmin_context *ctx = new_ctx();
        ctx_set(ctx, "promotions", promos_value(&cases[i].promos));
        expect_rule(tangostd_price_has_active_promotion, ctx, s, 2, cases[i].want, false, false, NULL, cases[i].name);
        toulmin_map_context_destroy(ctx);
    }
    free_in_specs(s, 2);
    tangostd_price_discount_spec_free(db);
}

/* TestHasCoupon_Branches */
static void test_has_coupon_branches(void) {
    tangostd_price_discount_spec *db = tangostd_price_discount_spec_new("SAVE30", 0.3, 0, 0, 0);
    tangostd_price_coupon c[] = {{"SAVE30", 5000}};
    tangostd_price_coupon_slice coupons = {c, 1};
    toulmin_spec *base = in_path("base-price", "basePrice"), *cp = in_path("coupons", "coupons");
    toulmin_spec *no_disc[] = {base, cp}, *with[] = {base, cp, &db->base};
    /* no discount spec or input */
    toulmin_context *ctx = new_ctx();
    ctx_set(ctx, "basePrice", toulmin_value_float(10000.0));
    ctx_set(ctx, "coupons", coupons_value(&coupons));
    expect_rule(tangostd_price_has_coupon, ctx, no_disc, 2, -1, true, false, NULL, "no discount spec or input");
    toulmin_map_context_destroy(ctx);
    /* base price wrong type */
    ctx = new_ctx();
    ctx_set(ctx, "basePrice", toulmin_value_string("not-a-float"));
    ctx_set(ctx, "coupons", coupons_value(&coupons));
    expect_rule(tangostd_price_has_coupon, ctx, with, 3, -1, true, false, NULL, "base price wrong type");
    toulmin_map_context_destroy(ctx);
    /* coupons wrong type */
    ctx = new_ctx();
    ctx_set(ctx, "basePrice", toulmin_value_float(10000.0));
    ctx_set(ctx, "coupons", toulmin_value_string("not-a-slice"));
    expect_rule(tangostd_price_has_coupon, ctx, with, 3, -1, true, false, NULL, "coupons wrong type");
    toulmin_map_context_destroy(ctx);
    /* base price unset */
    ctx = new_ctx();
    ctx_set(ctx, "coupons", coupons_value(&coupons));
    expect_rule(tangostd_price_has_coupon, ctx, with, 3, -1, true, false, NULL, "base price unset");
    toulmin_map_context_destroy(ctx);
    free_in_specs(no_disc, 2);
    tangostd_price_discount_spec_free(db);
}

/* TestHasCoupon */
static void test_has_coupon(void) {
    tangostd_price_discount_spec *db = tangostd_price_discount_spec_new("SAVE30", 0.3, 0, 0, 0);
    toulmin_spec *s[] = {in_path("base-price", "basePrice"), in_path("coupons", "coupons"), &db->base};
    tangostd_price_coupon c[] = {{"SAVE30", 5000}};
    struct {
        const char *name;
        double base;
        tangostd_price_coupon_slice coupons;
        double want;
    } cases[] = {
        {"has coupon, meets min", 10000, {c, 1}, 1},
        {"has coupon, under min", 3000, {c, 1}, -1},
        {"no coupons", 10000, {NULL, 0}, -1},
    };
    for (size_t i = 0; i < N(cases); i++) {
        toulmin_context *ctx = new_ctx();
        ctx_set(ctx, "basePrice", toulmin_value_float(cases[i].base));
        ctx_set(ctx, "coupons", coupons_value(&cases[i].coupons));
        expect_rule(tangostd_price_has_coupon, ctx, s, 3, cases[i].want, false, false, NULL, cases[i].name);
        toulmin_map_context_destroy(ctx);
    }
    free_in_specs(s, 3);
    tangostd_price_discount_spec_free(db);
}

/* TestIsAlreadyDiscounted_Branches */
static void test_is_already_discounted_branches(void) {
    toulmin_spec *meta[] = {in_path("request-metadata", "requestMetadata")};
    /* metadata wrong type */
    toulmin_context *ctx = new_ctx();
    ctx_set(ctx, "requestMetadata", toulmin_value_string("not-a-map"));
    expect_rule(tangostd_price_is_already_discounted, ctx, meta, 1, -1, true, false, NULL, "metadata wrong type");
    toulmin_map_context_destroy(ctx);
    /* metadata unset */
    ctx = new_ctx();
    expect_rule(tangostd_price_is_already_discounted, ctx, meta, 1, -1, true, false, NULL, "metadata unset");
    toulmin_map_context_destroy(ctx);
    /* discounted wrong type */
    ctx = new_ctx();
    ctx_set(ctx, "requestMetadata", meta_map("discounted", toulmin_value_string("yes")));
    expect_rule(tangostd_price_is_already_discounted, ctx, meta, 1, -1, false, false, NULL, "discounted wrong type");
    toulmin_map_context_destroy(ctx);
    free_in_specs(meta, 1);
}

/* TestIsAlreadyDiscounted */
static void test_is_already_discounted(void) {
    toulmin_spec *meta[] = {in_path("request-metadata", "requestMetadata")};
    struct {
        const char *name;
        toulmin_value *meta;
        double want;
    } cases[] = {
        {"discounted", meta_map("discounted", toulmin_value_bool(true)), 1},
        {"not discounted", meta_map(NULL, NULL), -1},
        /* Go nil 맵: C에서는 빈 맵(buildPriceContext와 같은 대응) */
        {"nil meta", meta_map(NULL, NULL), -1},
    };
    for (size_t i = 0; i < N(cases); i++) {
        toulmin_context *ctx = new_ctx();
        ctx_set(ctx, "requestMetadata", cases[i].meta);
        expect_rule(tangostd_price_is_already_discounted, ctx, meta, 1, cases[i].want, false, false, NULL, cases[i].name);
        toulmin_map_context_destroy(ctx);
    }
    free_in_specs(meta, 1);
}

/* TestIsBulkOrder_Branches */
static void test_is_bulk_order_branches(void) {
    tangostd_price_bulk_order_spec *b50 = tangostd_price_bulk_order_spec_new(50);
    toulmin_spec *qty[] = {in_path("quantity", "quantity")};
    toulmin_spec *with[] = {qty[0], &b50->base};
    /* no bulk spec or min-quantity input */
    toulmin_context *ctx = new_ctx();
    ctx_set(ctx, "quantity", toulmin_value_int(100));
    expect_rule(tangostd_price_is_bulk_order, ctx, qty, 1, -1, true, false, NULL, "no bulk spec or min-quantity input");
    toulmin_map_context_destroy(ctx);
    /* quantity wrong type */
    ctx = new_ctx();
    ctx_set(ctx, "quantity", toulmin_value_string("not-an-int"));
    expect_rule(tangostd_price_is_bulk_order, ctx, with, 2, -1, true, false, NULL, "quantity wrong type");
    toulmin_map_context_destroy(ctx);
    /* quantity unset */
    ctx = new_ctx();
    expect_rule(tangostd_price_is_bulk_order, ctx, with, 2, -1, true, false, NULL, "quantity unset");
    toulmin_map_context_destroy(ctx);
    free_in_specs(qty, 1);
    tangostd_price_bulk_order_spec_free(b50);
}

/* TestIsBulkOrder */
static void test_is_bulk_order(void) {
    struct {
        const char *name;
        int64_t qty, min;
        double want;
    } cases[] = {
        {"bulk", 100, 50, 1},
        {"equal", 50, 50, 1},
        {"not bulk", 10, 50, -1},
    };
    toulmin_spec *qty = in_path("quantity", "quantity");
    for (size_t i = 0; i < N(cases); i++) {
        tangostd_price_bulk_order_spec *b = tangostd_price_bulk_order_spec_new(cases[i].min);
        toulmin_spec *s[] = {qty, &b->base};
        toulmin_context *ctx = new_ctx();
        ctx_set(ctx, "quantity", toulmin_value_int(cases[i].qty));
        expect_rule(tangostd_price_is_bulk_order, ctx, s, 2, cases[i].want, false, false, NULL, cases[i].name);
        toulmin_map_context_destroy(ctx);
        tangostd_price_bulk_order_spec_free(b);
    }
    toulmin_spec_free(qty);
}

/* TestIsMemberLevel_Branches */
static void test_is_member_level_branches(void) {
    tangostd_price_discount_spec *d = tangostd_price_discount_spec_new("", 0, 0, 0, 0);
    tangostd_price_member_spec *mb = tangostd_price_member_spec_new("basic", d);
    toulmin_spec *only[] = {in_path("membership", "membership")};
    toulmin_spec *with[] = {only[0], &mb->base};
    /* no member spec or level input */
    toulmin_context *ctx = new_ctx();
    ctx_set(ctx, "membership", toulmin_value_string("basic"));
    expect_rule(tangostd_price_is_member_level, ctx, only, 1, -1, true, false, NULL, "no member spec or level input");
    toulmin_map_context_destroy(ctx);
    /* membership wrong type */
    ctx = new_ctx();
    ctx_set(ctx, "membership", toulmin_value_int(123));
    expect_rule(tangostd_price_is_member_level, ctx, with, 2, -1, true, false, NULL, "membership wrong type");
    toulmin_map_context_destroy(ctx);
    /* membership unset */
    ctx = new_ctx();
    expect_rule(tangostd_price_is_member_level, ctx, with, 2, -1, true, false, NULL, "membership unset");
    toulmin_map_context_destroy(ctx);
    free_in_specs(only, 1);
    tangostd_price_member_spec_free(mb);
    tangostd_price_discount_spec_free(d);
}

/* TestIsMemberLevel_NilUser */
static void test_is_member_level_nil_user(void) {
    tangostd_price_discount_spec *d = tangostd_price_discount_spec_new("", 0, 0, 0, 0);
    tangostd_price_member_spec *mb = tangostd_price_member_spec_new("basic", d);
    toulmin_spec *s[] = {in_path("membership", "membership"), &mb->base};
    toulmin_context *ctx = new_ctx();
    ctx_set(ctx, "membership", toulmin_value_string(""));
    expect_rule(tangostd_price_is_member_level, ctx, s, 2, -1, false, false, NULL, "nil user");
    toulmin_map_context_destroy(ctx);
    free_in_specs(s, 2);
    tangostd_price_member_spec_free(mb);
    tangostd_price_discount_spec_free(d);
}

/* TestIsMemberLevel */
static void test_is_member_level(void) {
    struct {
        const char *name, *membership, *level;
        double want;
    } cases[] = {
        {"basic match", "basic", "basic", 1},
        {"vip match", "vip", "vip", 1},
        {"mismatch", "basic", "gold", -1},
    };
    toulmin_spec *in = in_path("membership", "membership");
    for (size_t i = 0; i < N(cases); i++) {
        tangostd_price_discount_spec *d = tangostd_price_discount_spec_new(cases[i].level, 0.1, 0, 0, 0);
        tangostd_price_member_spec *mb = tangostd_price_member_spec_new(cases[i].level, d);
        toulmin_spec *s[] = {in, &mb->base};
        toulmin_context *ctx = new_ctx();
        ctx_set(ctx, "membership", toulmin_value_string(cases[i].membership));
        expect_rule(tangostd_price_is_member_level, ctx, s, 2, cases[i].want, false, true,
                    cases[i].want > 0 ? d : NULL, cases[i].name);
        toulmin_map_context_destroy(ctx);
        tangostd_price_member_spec_free(mb);
        tangostd_price_discount_spec_free(d);
    }
    toulmin_spec_free(in);
}

void run_tests(void) {
    test_funcs();
    test_discount_arg();
    test_num_arg();
    test_non_finite();
    test_pricer_evaluate_clamped_to_base_price_case();
    test_pricer_evaluate_graph_error_case();
    test_pricer_evaluate_nil_discount_evidence_case();
    test_pricer_evaluate_non_discount_evidence_case();
    test_pricer_evaluate_total_cap_max_not_positive_case();
    test_pricer_evaluate_total_cap_not_exceeded_case();
    test_has_active_promotion_inputs();
    test_has_coupon_inputs();
    test_is_already_discounted_inputs();
    test_is_bulk_order_inputs();
    test_is_member_level_inputs();
    test_build_price_context();
    test_spec_names();
    test_bulk_order_spec_validate();
    test_discount_spec_validate();
    test_member_spec_validate();
    test_spec_ids();
    test_calc_discount();
    test_new_pricer();
    test_pricer_applied_discounts_list();
    test_pricer_fixed_discount();
    test_pricer_no_discount();
    test_pricer_rate_discount();
    test_pricer_rate_with_max();
    test_pricer_total_cap();
    test_has_active_promotion_branches();
    test_has_active_promotion();
    test_has_coupon_branches();
    test_has_coupon();
    test_is_already_discounted_branches();
    test_is_already_discounted();
    test_is_bulk_order_branches();
    test_is_bulk_order();
    test_is_member_level_branches();
    test_is_member_level_nil_user();
    test_is_member_level();
}
