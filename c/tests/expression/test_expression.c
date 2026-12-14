#define _POSIX_C_SOURCE 200809L
#include <tangostd/expression.h>

#include <math.h>
#include <stdarg.h>
#include <stdlib.h>

#include "../../src/expression/expression_internal.h"
#include "test.h"

/* --- 값·spec 도우미 (만든 것은 spec·ctx가 가져가고 시험 끝에 모두 놓는다) --- */
static toulmin_value *I(int64_t i) { return toulmin_value_int(i); }
static toulmin_value *S(const char *s) { return toulmin_value_string(s); }
static toulmin_value *B(bool b) { return toulmin_value_bool(b); }
static toulmin_value *F(double f) { return toulmin_value_float(f); }
/* Go 형 있는 nil 포인터(*int64(nil)) */
static toulmin_value *NILPTR(void) { return toulmin_value_ptr("*int64", NULL, NULL); }
static toulmin_value *REF(const char *a) { const char *p[1] = {a}; return toulmin_value_ref(p, 1); }
static toulmin_value *REF2(const char *a, const char *b) { const char *p[2] = {a, b}; return toulmin_value_ref(p, 2); }
/* []any / []string 모두 LIST다. NULL 항목은 nil. */
static toulmin_value *LIST(size_t n, ...) {
    toulmin_value *l = toulmin_value_list();
    va_list ap;
    va_start(ap, n);
    for (size_t i = 0; i < n; i++) toulmin_value_list_append(l, va_arg(ap, toulmin_value *));
    va_end(ap);
    return l;
}
static void free_spec(void *p) { toulmin_spec_free(p); }
/* toulmin.NewStringListSpec(name, items)를 값으로(형 태그 "toulmin.StringListSpec") */
static toulmin_value *SLIST(const char *name, size_t n, const char *const *items) {
    return toulmin_value_ptr("toulmin.StringListSpec", toulmin_new_string_list_spec(name, items, n), free_spec);
}
static const char *const grade_items[] = {"VIP", "a,b", " GOLD"};
static toulmin_value *GRADES3(void) { return SLIST("grades", 3, grade_items); }

static toulmin_spec *iv(const char *name, toulmin_value *v) { return toulmin_in_spec_value(name, v); }
static toulmin_spec *ip(const char *name, const char *k) { const char *p[1] = {k}; return toulmin_in_spec_path(name, p, 1); }
static toulmin_spec *ip2(const char *name, const char *a, const char *b) {
    const char *p[2] = {a, b};
    return toulmin_in_spec_path(name, p, 2);
}

static toulmin_context *new_ctx(void) {
    toulmin_context *ctx = toulmin_map_context_create();
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    return ctx;
}

/* 여러 시험이 쓰는 맥락: score 700, grade VIP, flag true, blank "", grades StringListSpec[VIP] */
static toulmin_context *std_ctx(void) {
    toulmin_context *ctx = new_ctx();
    static const char *const vip[] = {"VIP"};
    ctx->set(ctx, "score", I(700));
    ctx->set(ctx, "grade", S("VIP"));
    ctx->set(ctx, "flag", B(true));
    ctx->set(ctx, "blank", S(""));
    ctx->set(ctx, "grades", SLIST("grades", 1, vip));
    return ctx;
}

/* 근거가 Fact{Where: "value", …}인지 */
static bool is_fact(const toulmin_value *ev) {
    toulmin_value *w = NULL;
    if (toulmin_value_kind_of(ev) != TOULMIN_VALUE_MAP || !toulmin_value_map_get(ev, "Where", &w)) return false;
    const char *s = toulmin_value_as_string(w, NULL);
    return s && strcmp(s, "value") == 0;
}

static const char *fact_expected(const toulmin_value *ev) {
    toulmin_value *e = NULL;
    if (!toulmin_value_map_get(ev, "Expected", &e)) return NULL;
    return toulmin_value_as_string(e, NULL);
}

/* rule을 n개 spec(가져간다)으로 불러 verdict와 Fact 근거를 확인한다. check_fact가 false면 verdict만 본다. */
static void run_rule(const char *test, toulmin_verdict_func rule, toulmin_context *ctx, const char *name,
                     double want, bool check_fact, size_t n, ...) {
    toulmin_spec *specs[4] = {0};
    va_list ap;
    va_start(ap, n);
    for (size_t i = 0; i < n; i++) specs[i] = va_arg(ap, toulmin_spec *);
    va_end(ap);
    double v = 0;
    void *ev = NULL;
    toulmin_status st = rule(ctx, specs, n, NULL, &v, &ev);
    bool good = st == TOULMIN_OK && v == want && (!check_fact || is_fact(ev));
    if (!good) fprintf(stderr, "%s %s: got %g; want %g\n", test, name, v, want);
    TANGOSTD_CHECK(good, name);
    toulmin_value_release(ev);
    for (size_t i = 0; i < n; i++) toulmin_spec_free(specs[i]);
}

#define CASE(rule, name, want, ...) \
    run_rule(#rule, rule, ctx, name, want, true, sizeof((toulmin_spec *[]){__VA_ARGS__}) / sizeof(toulmin_spec *), __VA_ARGS__)
#define CASE0(rule, name, want) run_rule(#rule, rule, ctx, name, want, true, 0)
#define VCASE(rule, name, want, ...) \
    run_rule(#rule, rule, ctx, name, want, false, sizeof((toulmin_spec *[]){__VA_ARGS__}) / sizeof(toulmin_spec *), __VA_ARGS__)

/* TestFuncs */
static void test_funcs(void) {
    toulmin_error *e = toulmin_registry_check(&tangostd_expression_funcs, "src/expression");
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    toulmin_error_free(e);
    ASSERT_TRUE(tangostd_expression_funcs.n == 23);
}

/* TestCompareNumeric */
static void test_compare_numeric(void) {
    struct { const char *op; toulmin_value *lhs, *rhs; bool want; } c[] = {
        {"is at least", S("x"), I(1), false},
        {"is at most", S("NaN"), I(1), false},
        {"is greater than", I(3), S("2"), true},
        {"is less than", F(3.5), I(2), false},
    };
    for (size_t i = 0; i < sizeof c / sizeof c[0]; i++) {
        ASSERT_TRUE(tangostd__expression_compare_numeric(c[i].op, c[i].lhs, c[i].rhs) == c[i].want);
        toulmin_value_release(c[i].lhs);
        toulmin_value_release(c[i].rhs);
    }
}

/* TestCompare */
static void test_compare(void) {
    struct { const char *op; toulmin_value *lhs; bool ok; toulmin_value *rhs; bool want; } c[] = {
        {"is empty", NULL, false, NULL, true},
        {"is empty", S("a"), true, NULL, false},
        {"is not empty", S("a"), true, NULL, true},
        {"is not empty", S("a"), false, NULL, false},
        {"equals", I(2), true, S("2"), true},
        {"equals", S("a"), true, NULL, false},
        {"equals ignoring case", S("ABC"), true, S("abc"), true},
        {"equals ignoring case", S("ABC"), true, S("abd"), false},
        {"is in", S("b"), true, S("a, b"), true},
        {"is in", S("c"), true, S("a, b"), false},
        {"is greater than", I(3), true, I(2), true},
        {"is less than", I(1), false, I(2), false},
        {"is at most", I(2), true, I(2), true},
        {"is at least", I(1), true, I(2), false},
        {"is between", I(1), true, I(1), false},
    };
    for (size_t i = 0; i < sizeof c / sizeof c[0]; i++) {
        bool got = tangostd__expression_compare(c[i].op, c[i].lhs, c[i].ok, c[i].rhs);
        if (got != c[i].want) fprintf(stderr, "TestCompare case %zu (%s)\n", i, c[i].op);
        ASSERT_TRUE(got == c[i].want);
        toulmin_value_release(c[i].lhs);
        toulmin_value_release(c[i].rhs);
    }
}

/* TestContainsEqual */
static void test_contains_equal(void) {
    struct { toulmin_value *lhs, *items; bool want; } c[] = {
        {S("2"), LIST(2, I(1), I(2)), true},
        {S("3"), LIST(2, I(1), I(2)), false},
        {S("1"), NULL, false},
        {S("<nil>"), LIST(1, (toulmin_value *)NULL), false},
    };
    for (size_t i = 0; i < sizeof c / sizeof c[0]; i++) {
        ASSERT_TRUE(tangostd__expression_contains_equal(c[i].lhs, c[i].items) == c[i].want);
        toulmin_value_release(c[i].lhs);
        toulmin_value_release(c[i].items);
    }
}

/* TestContainsString */
static void test_contains_string(void) {
    const char *ab[] = {"a", "b"};
    ASSERT_TRUE(tangostd__expression_contains_string(ab, 2, "b"));
    ASSERT_FALSE(tangostd__expression_contains_string(ab, 2, "B"));
    ASSERT_FALSE(tangostd__expression_contains_string(NULL, 0, "a"));
}

static bool fact_eq(const toulmin_value *ev, const char *expected, const toulmin_value *actual) {
    if (!is_fact(ev)) return false;
    const char *e = fact_expected(ev);
    toulmin_value *a = NULL;
    if (!e || strcmp(e, expected) != 0 || !toulmin_value_map_get(ev, "Actual", &a)) return false;
    if (actual == NULL) return toulmin_value_is_nil(a);
    const char *as = toulmin_value_as_string(a, NULL), *ws = toulmin_value_as_string(actual, NULL);
    return as && ws && strcmp(as, ws) == 0;
}

/* TestDecide */
static void test_decide(void) {
    toulmin_value *a = S("a"), *b = S("b"), *ignored = S("ignored"), *ev = NULL;
    ASSERT_TRUE(tangostd__expression_decide("equals", a, true, a, true, false, &ev) == 1);
    ASSERT_TRUE(fact_eq(ev, "equals a", a));
    toulmin_value_release(ev);
    ASSERT_TRUE(tangostd__expression_decide("equals", a, true, b, true, false, &ev) == -1);
    ASSERT_TRUE(fact_eq(ev, "equals b", a));
    toulmin_value_release(ev);
    ASSERT_TRUE(tangostd__expression_decide("is empty", ignored, false, NULL, false, false, &ev) == 1);
    ASSERT_TRUE(fact_eq(ev, "is empty", NULL));
    toulmin_value_release(ev);
    ASSERT_TRUE(tangostd__expression_decide("is empty", ignored, false, NULL, false, true, &ev) == -1);
    ASSERT_TRUE(fact_eq(ev, "is empty", NULL));
    toulmin_value_release(ev);
    toulmin_value_release(a);
    toulmin_value_release(b);
    toulmin_value_release(ignored);
}

/* TestEqualsIgnoreCase */
static void test_equals_ignore_case(void) {
    toulmin_context *ctx = new_ctx();
    ctx->set(ctx, "email", S("Person@Gmail.com"));
    toulmin_verdict_func r = tangostd_expression_equals_ignore_case;
    CASE(r, "same case", 1, iv("value", S("a@b.c")), iv("target", S("a@b.c")));
    CASE(r, "different case", 1, iv("value", S("A@B.C")), iv("target", S("a@b.c")));
    CASE(r, "unicode fold", 1, iv("value", S("ΣΑΣ")), iv("target", S("σας")));
    CASE(r, "different text", -1, iv("value", S("a@b.c")), iv("target", S("x@b.c")));
    CASE(r, "whitespace not trimmed", -1, iv("value", S(" a@b.c")), iv("target", S("a@b.c")));
    CASE(r, "empty strings", 1, iv("value", S("")), iv("target", S("")));
    CASE(r, "missing value", -1, iv("target", S("a")));
    CASE(r, "nil equals nothing, not even a missing target", -1, iv("value", NULL));
    CASE(r, "type mismatch: bool vs string", 1, iv("value", B(true)), iv("target", S("TRUE")));
    CASE(r, "ctx path", 1, ip("value", "email"), iv("target", S("person@gmail.com")));
    toulmin_map_context_destroy(ctx);
}

/* TestEquals */
static void test_equals(void) {
    toulmin_context *ctx = std_ctx();
    toulmin_verdict_func r = tangostd_expression_equals;
    CASE(r, "holds", 1, iv("value", S("VIP")), iv("target", S("VIP")));
    CASE(r, "fails", -1, iv("value", S("VIP")), iv("target", S("GOLD")));
    CASE(r, "boundary: case sensitive", -1, iv("value", S("vip")), iv("target", S("VIP")));
    CASE(r, "boundary: empty strings", 1, iv("value", S("")), iv("target", S("")));
    CASE(r, "missing value", -1, iv("target", S("VIP")));
    CASE(r, "absent ctx path", -1, ip("value", "nope"), iv("target", S("VIP")));
    CASE(r, "nil equals nothing, not even a missing target", -1, iv("value", NULL));
    CASE(r, "type mismatch: int64 vs string", 1, iv("value", I(5)), iv("target", S("5")));
    CASE(r, "type mismatch: bool vs string", 1, iv("value", B(true)), iv("target", S("true")));
    CASE(r, "type mismatch: float vs int", 1, iv("value", F(5)), iv("target", I(5)));
    CASE(r, "ctx path", 1, ip("value", "grade"), iv("target", S("VIP")));
    CASE(r, "ctx ref both sides", 1, iv("value", REF("grade")), iv("target", REF("grade")));
    toulmin_map_context_destroy(ctx);
}

/* TestInCommaList */
static void test_in_comma_list(void) {
    ASSERT_TRUE(tangostd__expression_in_comma_list("b", "a, b ,c"));
    ASSERT_FALSE(tangostd__expression_in_comma_list("d", "a,b,c"));
    ASSERT_FALSE(tangostd__expression_in_comma_list("", ""));
    ASSERT_FALSE(tangostd__expression_in_comma_list("", "a,,b"));
}

/* 크기 비교 네 rule과 그 부정형이 같이 쓰는 표(TestIsAtLeast 등). want는 긍정형 기준 순서대로. */
static void numeric_cases(const char *test, toulmin_verdict_func r, const double want[12]) {
    toulmin_context *ctx = std_ctx();
    (void)test;
    CASE(r, "holds int64", want[0], iv("value", I(test[0] == '<' ? 699 : 701)), iv("target", I(700)));
    CASE(r, "fails int64", want[1], iv("value", I(test[0] == '<' ? 701 : 699)), iv("target", I(700)));
    CASE(r, "boundary equal int64", want[2], iv("value", I(700)), iv("target", I(700)));
    CASE(r, "float vs int", want[3], iv("value", F(700.5)), iv("target", I(700)));
    CASE(r, "numeric string", want[4], iv("value", S(test[0] == '<' ? "699" : "701")), iv("target", S("700")));
    CASE(r, "missing value", want[5], iv("target", I(700)));
    CASE(r, "absent ctx path", want[6], ip("value", "nope"), iv("target", I(700)));
    CASE(r, "missing target", want[7], iv("value", I(1)));
    CASE(r, "type mismatch: not a number", want[8], iv("value", S("abc")), iv("target", I(700)));
    CASE(r, "type mismatch: bool", want[9], iv("value", B(true)), iv("target", I(700)));
    CASE(r, "ctx path", want[10], ip("value", "score"), iv("target", I(700)));
    CASE(r, "ctx ref", want[11], iv("value", REF("score")), iv("target", S(test[0] == '<' ? "701" : "699")));
    toulmin_map_context_destroy(ctx);
}

/* TestIsAtLeast / TestIsAtMost / TestIsGreaterThan / TestIsLessThan
   TestIsNotAtLeast / TestIsNotAtMost / TestIsNotGreaterThan / TestIsNotLessThan
   (test 첫 글자 '<'는 Go 표에서 value 699/701·"699"/"701"이 뒤바뀐 "작은 쪽" 표다) */
static void test_numeric_rules(void) {
    static const double at_least[12] = {1, -1, 1, 1, 1, -1, -1, -1, -1, -1, 1, 1};
    static const double not_at_least[12] = {-1, 1, -1, -1, -1, 1, 1, 1, 1, 1, -1, -1};
    static const double at_most[12] = {1, -1, 1, -1, 1, -1, -1, -1, -1, -1, 1, 1};
    static const double not_at_most[12] = {-1, 1, -1, 1, -1, 1, 1, 1, 1, 1, -1, -1};
    static const double greater[12] = {1, -1, -1, 1, 1, -1, -1, -1, -1, -1, -1, 1};
    static const double not_greater[12] = {-1, 1, 1, -1, -1, 1, 1, 1, 1, 1, 1, -1};
    static const double less[12] = {1, -1, -1, -1, 1, -1, -1, -1, -1, -1, -1, 1};
    static const double not_less[12] = {-1, 1, 1, 1, -1, 1, 1, 1, 1, 1, 1, -1};
    numeric_cases(">IsAtLeast", tangostd_expression_is_at_least, at_least);
    numeric_cases(">IsNotAtLeast", tangostd_expression_is_not_at_least, not_at_least);
    numeric_cases("<IsAtMost", tangostd_expression_is_at_most, at_most);
    numeric_cases("<IsNotAtMost", tangostd_expression_is_not_at_most, not_at_most);
    numeric_cases(">IsGreaterThan", tangostd_expression_is_greater_than, greater);
    numeric_cases(">IsNotGreaterThan", tangostd_expression_is_not_greater_than, not_greater);
    numeric_cases("<IsLessThan", tangostd_expression_is_less_than, less);
    numeric_cases("<IsNotLessThan", tangostd_expression_is_not_less_than, not_less);
}

/* TestIsEmpty / TestIsNotEmpty (want는 IsEmpty 기준, IsNotEmpty는 부호를 뒤집는다) */
static void empty_cases(toulmin_verdict_func r, double sign) {
    toulmin_context *ctx = std_ctx();
    CASE(r, "holds: empty string", sign * 1, iv("value", S("")));
    CASE(r, "fails: text", sign * -1, iv("value", S("x")));
    CASE(r, "holds: nil", sign * 1, iv("value", NULL));
    CASE(r, "boundary: zero is not empty", sign * -1, iv("value", I(0)));
    CASE(r, "boundary: space is not empty", sign * -1, iv("value", S(" ")));
    CASE0(r, "missing value", sign * 1);
    CASE(r, "absent ctx path", sign * 1, ip("value", "nope"));
    CASE(r, "type mismatch: false is not empty", sign * -1, iv("value", B(false)));
    CASE(r, "ctx path", sign * -1, ip("value", "grade"));
    CASE(r, "ctx ref absent", sign * 1, iv("value", REF("nope")));
    CASE(r, "ctx ref empty", sign * 1, iv("value", REF("blank")));
    toulmin_map_context_destroy(ctx);
}

static void test_is_empty(void) {
    empty_cases(tangostd_expression_is_empty, 1);
    empty_cases(tangostd_expression_is_not_empty, -1);
}

/* TestIsEmptyValue */
static void test_is_empty_value(void) {
    struct { toulmin_value *v; bool want; } c[] = {
        {NULL, true},
        {NILPTR(), true},
        {LIST(0), true},
        {LIST(1, S("a")), false},
        {toulmin_value_map(), true},
        {NULL, false}, /* map{"a":1}: 아래에서 채운다 */
        {S(""), true},
        {S("a"), false},
        {I(0), false},
    };
    c[5].v = toulmin_value_map();
    toulmin_value_map_set(c[5].v, "a", I(1));
    for (size_t i = 0; i < sizeof c / sizeof c[0]; i++) {
        bool got = tangostd__expression_is_empty_value(c[i].v);
        if (got != c[i].want) fprintf(stderr, "TestIsEmptyValue case %zu\n", i);
        ASSERT_TRUE(got == c[i].want);
        toulmin_value_release(c[i].v);
    }
}

/* TestIsInArray (IsIn과 IsNotIn을 함께 본다) */
static void in_array_case(toulmin_context *ctx, const char *name, double want, toulmin_spec *a, toulmin_spec *b) {
    size_t n = b ? 2 : 1;
    toulmin_spec *s[2] = {a, b};
    double v;
    void *ev = NULL;
    tangostd_expression_is_in(ctx, s, n, NULL, &v, &ev);
    bool good = v == want && is_fact(ev);
    if (!good) fprintf(stderr, "IsIn %s: got %g; want %g\n", name, v, want);
    TANGOSTD_CHECK(good, name);
    toulmin_value_release(ev);
    ev = NULL;
    tangostd_expression_is_not_in(ctx, s, n, NULL, &v, &ev);
    good = v == -want && is_fact(ev);
    if (!good) fprintf(stderr, "IsNotIn %s: got %g; want %g\n", name, v, -want);
    TANGOSTD_CHECK(good, name);
    toulmin_value_release(ev);
    toulmin_spec_free(a);
    toulmin_spec_free(b);
}

static void test_is_in_array(void) {
    toulmin_context *ctx = new_ctx();
    ctx->set(ctx, "grade", S("GOLD"));
    ctx->set(ctx, "allowed", LIST(2, S("VIP"), S("GOLD")));
    in_array_case(ctx, "[]any holds", 1, iv("value", S("GOLD")), iv("list", LIST(2, S("VIP"), S("GOLD"))));
    in_array_case(ctx, "[]any fails", -1, iv("value", S("SILVER")), iv("list", LIST(2, S("VIP"), S("GOLD"))));
    in_array_case(ctx, "[]any int64 in string elements", 1, iv("value", I(2)), iv("list", LIST(2, S("1"), S("2"))));
    in_array_case(ctx, "[]any string in int64 elements", 1, iv("value", S("2")), iv("list", LIST(2, I(1), I(2))));
    /* Go json.Number("2")는 C 값에 없다: %v 꼴이 같은 문자열 "2"로 옮긴다 */
    in_array_case(ctx, "[]any json.Number in int64 elements", 1, iv("value", S("2")), iv("list", LIST(1, I(2))));
    in_array_case(ctx, "[]any other number", -1, iv("value", I(3)), iv("list", LIST(2, I(1), S("2"))));
    in_array_case(ctx, "[]any element not trimmed", -1, iv("value", S("GOLD")), iv("list", LIST(1, S(" GOLD"))));
    in_array_case(ctx, "[]any element not split", -1, iv("value", S("a")), iv("list", LIST(1, S("a,b"))));
    in_array_case(ctx, "[]any comma element exact", 1, iv("value", S("a,b")), iv("list", LIST(1, S("a,b"))));
    in_array_case(ctx, "[]any case sensitive", -1, iv("value", S("gold")), iv("list", LIST(1, S("GOLD"))));
    in_array_case(ctx, "[]any bool element", 1, iv("value", B(true)), iv("list", LIST(1, S("true"))));
    in_array_case(ctx, "[]any empty", -1, iv("value", S("GOLD")), iv("list", LIST(0)));
    /* []any(nil): C에는 형 있는 nil 슬라이스가 없어 nil로 옮긴다("<nil>" 쉼표 목록 → 불성립) */
    in_array_case(ctx, "[]any nil", -1, iv("value", S("GOLD")), iv("list", NULL));
    in_array_case(ctx, "[]any missing value", -1, iv("list", LIST(1, S("GOLD"))), NULL);
    in_array_case(ctx, "[]any nil value is never a member, not even of nil", -1, iv("value", NULL),
                  iv("list", LIST(1, (toulmin_value *)NULL)));
    in_array_case(ctx, "[]any nil value vs strings", -1, iv("value", NULL), iv("list", LIST(2, S(""), S("GOLD"))));
    in_array_case(ctx, "[]string holds", 1, iv("value", S("GOLD")), iv("list", LIST(2, S("VIP"), S("GOLD"))));
    in_array_case(ctx, "[]string int64 value", 1, iv("value", I(2)), iv("list", LIST(2, S("1"), S("2"))));
    in_array_case(ctx, "[]string fails", -1, iv("value", S("SILVER")), iv("list", LIST(2, S("VIP"), S("GOLD"))));
    in_array_case(ctx, "[]string not trimmed", -1, iv("value", S("GOLD")), iv("list", LIST(1, S(" GOLD"))));
    in_array_case(ctx, "[]string empty", -1, iv("value", S("")), iv("list", LIST(0)));
    in_array_case(ctx, "ctx path value, ctx ref array", 1, ip("value", "grade"), iv("list", REF("allowed")));
    in_array_case(ctx, "comma string still works", 1, iv("value", S("GOLD")), iv("list", S("VIP, GOLD")));
    toulmin_map_context_destroy(ctx);
}

/* TestIsIn / TestIsNotIn (want는 IsIn 기준) */
static void in_cases(toulmin_verdict_func r, double sign) {
    toulmin_context *ctx = std_ctx();
    CASE(r, "holds: comma list", sign * 1, iv("value", S("GOLD")), iv("list", S("VIP, GOLD")));
    CASE(r, "fails: comma list", sign * -1, iv("value", S("SILVER")), iv("list", S("VIP, GOLD")));
    CASE(r, "boundary: comma list trims spaces", sign * 1, iv("value", S("GOLD")), iv("list", S(" VIP ,  GOLD ")));
    CASE(r, "holds: list spec exact", sign * 1, iv("value", S("a,b")), iv("list", GRADES3()));
    CASE(r, "boundary: list spec does not split", sign * -1, iv("value", S("a")), iv("list", GRADES3()));
    CASE(r, "boundary: list spec does not trim", sign * -1, iv("value", S("GOLD")), iv("list", GRADES3()));
    CASE(r, "boundary: list spec case sensitive", sign * -1, iv("value", S("vip")), iv("list", GRADES3()));
    CASE(r, "missing value", sign * -1, iv("list", S("VIP")));
    CASE(r, "absent ctx path", sign * -1, ip("value", "nope"), iv("list", S("VIP")));
    CASE(r, "missing list", sign * -1, iv("value", S("VIP")));
    CASE(r, "type mismatch: int64 in string list", sign * 1, iv("value", I(2)), iv("list", S("1, 2, 3")));
    CASE(r, "ctx path", sign * 1, ip("value", "grade"), iv("list", GRADES3()));
    CASE(r, "ctx ref list", sign * 1, iv("value", S("VIP")), iv("list", REF("grades")));
    toulmin_map_context_destroy(ctx);
}

static void test_is_in(void) {
    in_cases(tangostd_expression_is_in, 1);
    in_cases(tangostd_expression_is_not_in, -1);
}

/* TestIsMember */
static void test_is_member(void) {
    const char *roles[] = {"a", "b"};
    struct { toulmin_value *lhs; bool ok; toulmin_value *rhs; bool want; } c[] = {
        {S("a"), false, S("a"), false},
        {NULL, true, S("a"), false},
        {S("b"), true, SLIST("roles", 2, roles), true},
        {I(2), true, LIST(2, S("1"), S("2")), true},
        {S("c"), true, LIST(2, S("a"), S("b")), false},
        {S("2"), true, LIST(1, I(2)), true},
        {S("b"), true, S("a, b"), true},
        {S("c"), true, S("a, b"), false},
    };
    for (size_t i = 0; i < sizeof c / sizeof c[0]; i++) {
        bool got = tangostd__expression_is_member(c[i].lhs, c[i].ok, c[i].rhs);
        if (got != c[i].want) fprintf(stderr, "TestIsMember case %zu\n", i);
        ASSERT_TRUE(got == c[i].want);
        toulmin_value_release(c[i].lhs);
        toulmin_value_release(c[i].rhs);
    }
}

/* TestIsNil (C로 나타낼 수 있는 것만: nil 맵·슬라이스·func·chan은 C 값에 없다) */
static void test_is_nil(void) {
    static int64_t one = 1;
    toulmin_value *p = NILPTR(), *q = toulmin_value_ptr("*int64", &one, NULL), *e = LIST(0), *z = I(0), *s = S("");
    ASSERT_TRUE(tangostd__expression_is_nil(NULL));
    ASSERT_TRUE(tangostd__expression_is_nil(toulmin_value_nil()));
    ASSERT_TRUE(tangostd__expression_is_nil(p));
    ASSERT_FALSE(tangostd__expression_is_nil(q));
    ASSERT_FALSE(tangostd__expression_is_nil(e));
    ASSERT_FALSE(tangostd__expression_is_nil(z));
    ASSERT_FALSE(tangostd__expression_is_nil(s));
    toulmin_value_release(p);
    toulmin_value_release(q);
    toulmin_value_release(e);
    toulmin_value_release(z);
    toulmin_value_release(s);
}

/* TestIsTrue / TestIsNotTrue (want는 IsTrue 기준) */
static void true_cases(toulmin_verdict_func r, double sign) {
    toulmin_context *ctx = std_ctx();
    CASE(r, "holds: bool", sign * 1, iv("value", B(true)));
    CASE(r, "fails: bool", sign * -1, iv("value", B(false)));
    CASE(r, "holds: string true", sign * 1, iv("value", S("true")));
    CASE(r, "boundary: case sensitive", sign * -1, iv("value", S("True")));
    CASE0(r, "missing value", sign * -1);
    CASE(r, "absent ctx path", sign * -1, ip("value", "nope"));
    CASE(r, "type mismatch: int64 1", sign * -1, iv("value", I(1)));
    CASE(r, "ctx path", sign * 1, ip("value", "flag"));
    CASE(r, "ctx ref", sign * 1, iv("value", REF("flag")));
    CASE(r, "absent ctx ref", sign * -1, iv("value", REF("nope")));
    toulmin_map_context_destroy(ctx);
}

static void test_is_true(void) {
    true_cases(tangostd_expression_is_true, 1);
    true_cases(tangostd_expression_is_not_true, -1);
}

/* TestJudge */
static void test_judge(void) {
    struct { toulmin_spec *s[2]; size_t n; const char *op, *rhs; bool negate; double want; } c[] = {
        {{iv("value", S("a")), iv("target", S("a"))}, 2, "equals", "target", false, 1},
        {{iv("value", S("a")), NULL}, 1, "equals", "target", false, -1},
        {{NULL, NULL}, 0, "is empty", "", false, 1},
        {{iv("value", S("a")), NULL}, 1, "is empty", "", true, 1},
    };
    for (size_t i = 0; i < sizeof c / sizeof c[0]; i++) {
        toulmin_context *ctx = new_ctx();
        toulmin_value *ev = NULL;
        ASSERT_TRUE(tangostd__expression_judge(ctx, c[i].s, c[i].n, c[i].op, c[i].rhs, c[i].negate, &ev) == c[i].want);
        toulmin_value_release(ev);
        toulmin_spec_free(c[i].s[0]);
        toulmin_spec_free(c[i].s[1]);
        toulmin_map_context_destroy(ctx);
    }
}

/* TestNilSpoof */
static void test_nil_spoof(void) {
    toulmin_context *ctx = new_ctx();
    static int64_t one = 1;
    VCASE(tangostd_expression_equals, "Equals: both nil", -1, iv("value", NULL), iv("target", NULL));
    VCASE(tangostd_expression_equals, "Equals: missing owner vs missing user", -1, ip("value", "owner"), ip("target", "user"));
    VCASE(tangostd_expression_equals, "Equals: \"<nil>\" vs nil target", -1, iv("value", S("<nil>")), iv("target", NULL));
    VCASE(tangostd_expression_equals, "Equals: \"<nil>\" vs typed nil", -1, iv("value", S("<nil>")), iv("target", NILPTR()));
    VCASE(tangostd_expression_equals, "Equals: typed nil vs typed nil", -1, iv("value", NILPTR()), iv("target", NILPTR()));
    VCASE(tangostd_expression_equals, "Equals: normal values", 1, iv("value", I(7)), iv("target", S("7")));
    VCASE(tangostd_expression_equals, "Equals: pointer to value", 1, iv("value", toulmin_value_ptr("*int64", &one, NULL)),
          iv("target", toulmin_value_ptr("*int64", &one, NULL)));
    VCASE(tangostd_expression_equals_ignore_case, "EqualsIgnoreCase: \"<NIL>\" vs nil", -1, iv("value", S("<NIL>")),
          iv("target", NULL));
    VCASE(tangostd_expression_equals_ignore_case, "EqualsIgnoreCase: normal", 1, iv("value", S("A@X.test")),
          iv("target", S("a@x.TEST")));
    VCASE(tangostd_expression_not_equals, "NotEquals: \"<nil>\" vs nil", 1, iv("value", S("<nil>")), iv("target", NULL));
    VCASE(tangostd_expression_is_not_empty, "IsNotEmpty: typed nil pointer", -1, iv("value", NILPTR()));
    /* nil map: C에는 형 있는 nil 맵이 없어 nil로 옮긴다 */
    VCASE(tangostd_expression_is_not_empty, "IsNotEmpty: nil map", -1, iv("value", NULL));
    VCASE(tangostd_expression_is_not_empty, "IsNotEmpty: empty slice", -1, iv("value", LIST(0)));
    VCASE(tangostd_expression_is_not_empty, "IsNotEmpty: empty map", -1, iv("value", toulmin_value_map()));
    VCASE(tangostd_expression_is_not_empty, "IsNotEmpty: slice with element", 1, iv("value", LIST(1, S("admin"))));
    VCASE(tangostd_expression_is_not_empty, "IsNotEmpty: zero number", 1, iv("value", I(0)));
    VCASE(tangostd_expression_is_empty, "IsEmpty: typed nil pointer", 1, iv("value", NILPTR()));
    VCASE(tangostd_expression_is_empty, "IsEmpty: empty slice", 1, iv("value", LIST(0)));
    VCASE(tangostd_expression_is_in, "IsIn: typed nil in \"<nil>\"", -1, iv("value", NILPTR()), iv("list", S("<nil>")));
    VCASE(tangostd_expression_is_in, "IsIn: empty value in empty list", -1, iv("value", S("")), iv("list", S("")));
    VCASE(tangostd_expression_is_in, "IsIn: empty value in list with empty item", -1, iv("value", S("")), iv("list", S("a, ,b")));
    VCASE(tangostd_expression_is_in, "IsIn: normal member", 1, iv("value", S("b")), iv("list", S("a, ,b")));
    toulmin_map_context_destroy(ctx);
}

/* TestNonFinite */
static void test_non_finite(void) {
    toulmin_context *ctx = new_ctx();
    VCASE(tangostd_expression_is_greater_than, "IsGreaterThan: \"Inf\" > limit", -1, iv("value", S("Inf")), iv("target", I(100)));
    VCASE(tangostd_expression_is_greater_than, "IsGreaterThan: \"infinity\" > limit", -1, iv("value", S("infinity")),
          iv("target", I(100)));
    VCASE(tangostd_expression_is_less_than, "IsLessThan: \"-Inf\" < limit", -1, iv("value", S("-Inf")), iv("target", I(100)));
    VCASE(tangostd_expression_is_at_most, "IsAtMost: float NaN", -1, iv("value", F(NAN)), iv("target", I(100)));
    VCASE(tangostd_expression_is_at_least, "IsAtLeast: target +Inf", -1, iv("value", I(1)), iv("target", F(INFINITY)));
    VCASE(tangostd_expression_is_greater_than, "IsGreaterThan: finite holds", 1, iv("value", S("101")), iv("target", I(100)));
    VCASE(tangostd_expression_is_at_most, "IsAtMost: finite holds", 1, iv("value", F(99.5)), iv("target", I(100)));
    toulmin_map_context_destroy(ctx);
}

/* TestNotEqualsIgnoreCase */
static void test_not_equals_ignore_case(void) {
    toulmin_context *ctx = new_ctx();
    struct { const char *name, *value, *target; double want; } c[] = {
        {"different case is equal", "A@B.C", "a@b.c", -1},
        {"different text", "a@b.c", "x@b.c", 1},
        {"missing value", NULL, "a", 1},
    };
    for (size_t i = 0; i < sizeof c / sizeof c[0]; i++) {
        toulmin_spec *s[2];
        size_t n = 0;
        if (c[i].value) s[n++] = iv("value", S(c[i].value));
        s[n++] = iv("target", S(c[i].target));
        double v;
        void *ev = NULL;
        tangostd_expression_not_equals_ignore_case(ctx, s, n, NULL, &v, &ev);
        char want_exp[64];
        snprintf(want_exp, sizeof want_exp, "equals ignoring case %s", c[i].target);
        const char *got_exp = is_fact(ev) ? fact_expected(ev) : NULL;
        bool good = v == c[i].want && got_exp && strcmp(got_exp, want_exp) == 0;
        if (!good) fprintf(stderr, "TestNotEqualsIgnoreCase %s: got %g\n", c[i].name, v);
        TANGOSTD_CHECK(good, c[i].name);
        toulmin_value_release(ev);
        for (size_t k = 0; k < n; k++) toulmin_spec_free(s[k]);
    }
    toulmin_map_context_destroy(ctx);
}

/* TestNotEquals */
static void test_not_equals(void) {
    toulmin_context *ctx = std_ctx();
    toulmin_verdict_func r = tangostd_expression_not_equals;
    CASE(r, "holds", -1, iv("value", S("VIP")), iv("target", S("VIP")));
    CASE(r, "fails", 1, iv("value", S("VIP")), iv("target", S("GOLD")));
    CASE(r, "boundary: case sensitive", 1, iv("value", S("vip")), iv("target", S("VIP")));
    CASE(r, "boundary: empty strings", -1, iv("value", S("")), iv("target", S("")));
    CASE(r, "missing value", 1, iv("target", S("VIP")));
    CASE(r, "absent ctx path", 1, ip("value", "nope"), iv("target", S("VIP")));
    CASE(r, "nil equals nothing, not even a missing target", 1, iv("value", NULL));
    CASE(r, "type mismatch: int64 vs string", -1, iv("value", I(5)), iv("target", S("5")));
    CASE(r, "type mismatch: bool vs string", -1, iv("value", B(true)), iv("target", S("true")));
    CASE(r, "type mismatch: float vs int", -1, iv("value", F(5)), iv("target", I(5)));
    CASE(r, "ctx path", -1, ip("value", "grade"), iv("target", S("VIP")));
    CASE(r, "ctx ref both sides", -1, iv("value", REF("grade")), iv("target", REF("grade")));
    toulmin_map_context_destroy(ctx);
}

/* TestNullValue */
static void test_null_value(void) {
    toulmin_context *ctx = new_ctx();
    toulmin_value *body = toulmin_value_map();
    toulmin_value_map_set(body, "password", NULL);
    ctx->set(ctx, "body", body);
    struct { const char *op; toulmin_verdict_func rule; double want; } checks[] = {
        {"IsEmpty", tangostd_expression_is_empty, 1},
        {"IsNotEmpty", tangostd_expression_is_not_empty, -1},
        {"Equals", tangostd_expression_equals, -1},
        {"IsIn", tangostd_expression_is_in, -1},
        {"IsTrue", tangostd_expression_is_true, -1},
        {"IsNotTrue", tangostd_expression_is_not_true, 1},
    };
    const char *names[] = {"null path", "null ref", "absent ref", "null literal", "absent ctx key"};
    for (size_t vi = 0; vi < 5; vi++) {
        for (size_t ci = 0; ci < sizeof checks / sizeof checks[0]; ci++) {
            toulmin_spec *value;
            switch (vi) {
            case 0: value = ip2("value", "body", "password"); break;
            case 1: value = iv("value", REF2("body", "password")); break;
            case 2: value = iv("value", REF2("body", "none")); break;
            case 3: value = iv("value", NULL); break;
            default: value = ip("value", "none"); break;
            }
            toulmin_spec *s[3] = {value, iv("target", S("")), iv("list", LIST(2, (toulmin_value *)NULL, S("")))};
            double v;
            void *ev = NULL;
            checks[ci].rule(ctx, s, 3, NULL, &v, &ev);
            if (v != checks[ci].want) fprintf(stderr, "TestNullValue %s %s: got %g\n", names[vi], checks[ci].op, v);
            TANGOSTD_CHECK(v == checks[ci].want, checks[ci].op);
            toulmin_value_release(ev);
            for (size_t k = 0; k < 3; k++) toulmin_spec_free(s[k]);
        }
    }
    toulmin_map_context_destroy(ctx);
}

/* TestNumbers */
static void test_numbers(void) {
    struct { toulmin_value *lhs, *rhs; double fv, tv; bool ok; } c[] = {
        {I(2), S("3.5"), 2, 3.5, true},
        {S("x"), I(1), 0, 0, false},
        {I(1), S("y"), 0, 0, false},
        {F(NAN), I(1), 0, 0, false},
        {I(1), S("NaN"), 0, 0, false},
        {F(INFINITY), I(1), 0, 0, false},
        {I(1), S("-Inf"), 0, 0, false},
    };
    for (size_t i = 0; i < sizeof c / sizeof c[0]; i++) {
        double fv = -9, tv = -9;
        bool ok = tangostd__expression_numbers(c[i].lhs, c[i].rhs, &fv, &tv);
        if (fv != c[i].fv || tv != c[i].tv || ok != c[i].ok) fprintf(stderr, "TestNumbers case %zu\n", i);
        ASSERT_TRUE(fv == c[i].fv && tv == c[i].tv && ok == c[i].ok);
        toulmin_value_release(c[i].lhs);
        toulmin_value_release(c[i].rhs);
    }
}

/* TestNumericOp */
static void test_numeric_op(void) {
    struct { const char *op; double fv, tv; bool want; } c[] = {
        {"is greater than", 2, 1, true}, {"is greater than", 1, 1, false},
        {"is less than", 1, 2, true},    {"is less than", 2, 2, false},
        {"is at most", 2, 2, true},      {"is at most", 3, 2, false},
        {"is at least", 2, 2, true},     {"is at least", 1, 2, false},
    };
    for (size_t i = 0; i < sizeof c / sizeof c[0]; i++)
        ASSERT_TRUE(tangostd__expression_numeric_op(c[i].op, c[i].fv, c[i].tv) == c[i].want);
}

static int visits;
static toulmin_error *visit(toulmin_context *ctx,toulmin_spec *const *a,size_t n,void *data) {
    (void)data;
    ASSERT_NULL(ctx->get(ctx,"parent"));
    toulmin_value *x=NULL;
    toulmin_error *e=toulmin_arg(ctx,a,n,"item",TOULMIN_VALUE_STRING,&x);
    ASSERT_NULL(e);
    toulmin_value_release(x);
    visits++;
    return visits==2?toulmin_errorf("stop"):NULL;
}
static void test_collections(void) {
    toulmin_context *ctx=toulmin_map_context_create();
    ctx->set(ctx,"parent",&visits);
    toulmin_value *map=toulmin_value_map();
    toulmin_value_map_set(map,"flag",NULL);
    toulmin_func_entry entry={"Visit",NULL,visit,NULL};
    toulmin_spec *a[]={
        toulmin_in_spec_value("value",map),toulmin_in_spec_value("key",S("flag")),
        toulmin_in_spec_value("max",I(0)),toulmin_in_spec_value("list",LIST(2,S("a"),S("a"))),
        toulmin_in_spec_value("items",LIST(3,S("a"),S("b"),S("c"))),
        toulmin_in_spec_value("do",toulmin_value_ptr("toulmin.FuncEntry",&entry,NULL)),
        toulmin_in_spec_value("value",S("a1")),toulmin_in_spec_value("pattern",S("^[a-z][0-9]$")),
        toulmin_in_spec_value("list",LIST(3,S("a"),S("a"),I(1)))
    };
    void *ev=NULL;
    double v;
    ASSERT_TRUE(!tangostd_expression_has_key(ctx,a,2,NULL,&v,&ev) && v==1);
    toulmin_value_release(ev);
    ASSERT_TRUE(!tangostd_expression_count_exceeds(ctx,a,3,NULL,&v,&ev) && v==1);
    toulmin_value_release(ev);
    ASSERT_TRUE(!tangostd_expression_has_duplicates(ctx,a,4,NULL,&v,&ev) && v==1);
    toulmin_value_release(ev);
    ASSERT_TRUE(!tangostd_expression_has_duplicates(ctx,a+8,1,NULL,&v,&ev) && v==-1 && toulmin_value_as_error(ev));
    toulmin_value_release(ev);
    ASSERT_TRUE(!tangostd_expression_matches_pattern(ctx,a+6,2,NULL,&v,&ev) && v==1);
    toulmin_value_release(ev);
    toulmin_error *e=tangostd_expression_each(ctx,a+4,2,NULL);
    ASSERT_TRUE(e && visits==2 && strstr(toulmin_error_message(e),"Each[1]"));
    toulmin_error_free(e);
    for (int i=0;i<9;i++) toulmin_spec_free(a[i]);
    toulmin_map_context_destroy(ctx);
}

void run_tests(void) {
    test_collections();
    test_funcs();
    test_compare_numeric();
    test_compare();
    test_contains_equal();
    test_contains_string();
    test_decide();
    test_equals_ignore_case();
    test_equals();
    test_in_comma_list();
    test_numeric_rules();
    test_is_empty();
    test_is_empty_value();
    test_is_in_array();
    test_is_in();
    test_is_member();
    test_is_nil();
    test_is_true();
    test_judge();
    test_nil_spoof();
    test_non_finite();
    test_not_equals_ignore_case();
    test_not_equals();
    test_null_value();
    test_numbers();
    test_numeric_op();
}
