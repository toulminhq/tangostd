#define _POSIX_C_SOURCE 200809L
#include <tangostd/policy.h>

#include <stdlib.h>

#include "../../src/policy/policy_internal.h"
#include "test.h"

/* --- 도우미 --- */

/* 만든 spec을 모아 두었다가 한꺼번에 놓는다(toulmin·policy spec 모두). */
static toulmin_spec *pool[128];
static size_t n_pool;
static toulmin_spec *track(toulmin_spec *s) {
    if (n_pool < sizeof pool / sizeof pool[0]) pool[n_pool++] = s;
    return s;
}
static void free_pool(void) {
    for (size_t i = 0; i < n_pool; i++) {
        toulmin_spec_free(pool[i]);
        tangostd_policy_spec_free(pool[i]);
    }
    n_pool = 0;
}

static toulmin_spec *in_v(const char *name, toulmin_value *v) { return track(toulmin_in_spec_value(name, v)); }
static toulmin_spec *in_p(const char *name, const char *key) {
    const char *path[1] = {key};
    return track(toulmin_in_spec_path(name, path, 1));
}
static toulmin_spec *in_s(const char *name, const char *v) { return in_v(name, toulmin_value_string(v)); }
static toulmin_spec *in_i(const char *name, int64_t v) { return in_v(name, toulmin_value_int(v)); }
static toulmin_spec *header_spec(const char *h) { return track(&tangostd_policy_new_header_spec(h)->base); }
static toulmin_spec *role_spec(const char *r) { return track(&tangostd_policy_new_role_spec(r)->base); }
static toulmin_spec *owner_spec(void) { return track(&tangostd_policy_new_owner_spec()->base); }
static toulmin_spec *ip_list_spec(const char *purpose, const char *const *items, size_t n) {
    return track(&tangostd_policy_new_ip_list_spec(purpose, items, n)->base);
}

static toulmin_context *ctx_new(void) {
    toulmin_context *ctx = toulmin_map_context_create();
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    return ctx;
}
static void set(toulmin_context *ctx, const char *key, toulmin_value *v) { ctx->set(ctx, key, v); }

static toulmin_value *strings(const char *const *items, size_t n) {
    toulmin_value *l = toulmin_value_list();
    for (size_t i = 0; i < n; i++) toulmin_value_list_append(l, toulmin_value_string(items[i]));
    return l;
}

/* testUser / nilUserClaims */
typedef struct test_user { const char *id, *role, *email; } test_user;
static test_user user_u1 = {"u1", "admin", ""};
static toulmin_value *user_value(test_user *u) { return toulmin_value_ptr("*policy.testUser", u, NULL); }

/* mockLimiter */
typedef struct mock_limiter { const char *limited; } mock_limiter;
static bool mock_is_limited(void *self, const char *key) {
    const mock_limiter *m = self;
    return m->limited && strcmp(m->limited, key) == 0;
}
static mock_limiter mock = {"1.2.3.4"};
static tangostd_policy_rate_limiter mock_rl = {mock_is_limited, &mock};
static toulmin_value *limiter_value(void) { return toulmin_value_ptr(TANGOSTD_POLICY_RATE_LIMITER_TYPE, &mock_rl, NULL); }

/* 규칙을 부르고 verdict를 돌려준다. *ev_kind: 0 = 근거 NULL, 1 = 오류 근거, 2 = 그 밖. 근거는 놓는다. */
static double call(toulmin_verdict_func fn, toulmin_context *ctx, toulmin_spec *const *specs, size_t n, int *ev_kind) {
    double v = 0;
    void *ev = (void *)1;
    toulmin_status st = fn(ctx, specs, n, NULL, &v, &ev);
    ASSERT_TRUE(st == TOULMIN_OK);
    int kind = ev == NULL ? 0 : toulmin_value_kind_of(ev) == TOULMIN_VALUE_ERROR ? 1 : 2;
    if (ev_kind) *ev_kind = kind;
    toulmin_value_release(ev);
    return v;
}

typedef struct rule_case {
    const char   *name;
    toulmin_spec *specs[6];
    size_t        n;
    double        want;
    bool          want_err;
} rule_case;

static void run_rule_cases(toulmin_verdict_func fn, toulmin_context *ctx, const rule_case *cases, size_t n) {
    for (size_t i = 0; i < n; i++) {
        int kind;
        double got = call(fn, ctx, cases[i].specs, cases[i].n, &kind);
        bool ok = got == cases[i].want && (kind == 1) == cases[i].want_err && (cases[i].want_err || kind == 0);
        if (!ok) fprintf(stderr, "case %s: got (%g, ev %d), want %g err=%d\n", cases[i].name, got, kind, cases[i].want,
                         cases[i].want_err);
        ASSERT_TRUE(ok);
    }
}
#define RUN_CASES(fn, ctx, cases) run_rule_cases(fn, ctx, cases, sizeof cases / sizeof cases[0])

/* --- 시험 --- */

/* TestFuncs */
static void test_funcs(void) {
    toulmin_error *e = toulmin_registry_check(&tangostd_policy_funcs, "src/policy");
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    toulmin_error_free(e);
}

/* TestHasHeaderRule */
static void test_has_header_rule(void) {
    toulmin_context *ctx = ctx_new();
    toulmin_value *h = toulmin_value_map();
    toulmin_value_map_set(h, "X-Token", toulmin_value_string("secret"));
    toulmin_value_map_set(h, "X-Empty", toulmin_value_string(""));
    set(ctx, "headers", h);
    set(ctx, "bad", toulmin_value_string("not-a-map"));
    toulmin_spec *headers = in_p("headers", "headers");
    rule_case cases[] = {
        {"HeaderSpec present", {headers, header_spec("X-Token")}, 2, 1, false},
        {"HeaderSpec empty value", {header_spec("X-Empty"), headers}, 2, -1, false},
        {"HeaderSpec absent", {headers, header_spec("X-Other")}, 2, -1, false},
        {"in header present", {headers, in_s("header", "X-Token")}, 2, 1, false},
        {"in header absent", {headers, in_s("header", "X-Other")}, 2, -1, false},
        {"headers missing", {header_spec("X-Token")}, 1, -1, false},
        {"header missing", {headers}, 1, -1, true},
        {"headers wrong type", {header_spec("X-Token"), in_p("headers", "bad")}, 2, -1, true},
    };
    RUN_CASES(tangostd_policy_has_header, ctx, cases);
    free_pool();
    toulmin_map_context_destroy(ctx);
}

/* TestIsAuthenticatedRule */
static void test_is_authenticated_rule(void) {
    toulmin_context *ctx = ctx_new();
    set(ctx, "user", user_value(&user_u1));
    set(ctx, "nobody", toulmin_value_nil());
    rule_case cases[] = {
        {"user from ctx path", {in_p("user", "user")}, 1, 1, false},
        {"user literal", {in_s("user", "alice")}, 1, 1, false},
        {"user nil", {in_p("user", "nobody")}, 1, -1, false},
        {"user missing", {NULL}, 0, -1, false},
    };
    RUN_CASES(tangostd_policy_is_authenticated, ctx, cases);
    free_pool();
    toulmin_map_context_destroy(ctx);
}

/* TestIsInRoleRule */
static void test_is_in_role_rule(void) {
    toulmin_context *ctx = ctx_new();
    set(ctx, "user", user_value(&user_u1));
    set(ctx, "role", toulmin_value_string("admin"));
    toulmin_spec *user = in_p("user", "user"), *user_role = in_p("user-role", "role");
    rule_case cases[] = {
        {"RoleSpec match", {user, user_role, role_spec("admin")}, 3, 1, false},
        {"RoleSpec mismatch", {role_spec("editor"), user, user_role}, 3, -1, false},
        {"RoleSpec wins over in role", {user, user_role, in_s("role", "editor"), role_spec("admin")}, 4, 1, false},
        {"in role match", {user, user_role, in_s("role", "admin")}, 3, 1, false},
        {"in role mismatch", {user, user_role, in_s("role", "editor")}, 3, -1, false},
        {"no user", {user_role, role_spec("admin")}, 2, -1, false},
        {"user-role missing", {user, role_spec("admin")}, 2, -1, true},
        {"role missing", {user, user_role}, 2, -1, true},
        {"role wrong type", {user, user_role, in_v("role", toulmin_value_bool(true))}, 3, -1, true},
        {"role number vs name", {user, user_role, in_i("role", 1)}, 3, -1, false},
    };
    RUN_CASES(tangostd_policy_is_in_role, ctx, cases);
    free_pool();
    toulmin_map_context_destroy(ctx);
}

/* TestIsIPInListRule */
static void test_is_ip_in_list_rule(void) {
    toulmin_context *ctx = ctx_new();
    set(ctx, "clientIP", toulmin_value_string("1.2.3.4"));
    set(ctx, "badIP", toulmin_value_int(12345));
    toulmin_spec *ip = in_p("client-ip", "clientIP");
    const char *block_items[] = {"9.9.9.9", "1.2.3.4"};
    const char *other_items[] = {"10.0.0.1"};
    const char *one[] = {"1.2.3.4"};
    toulmin_spec *block = ip_list_spec("blocklist", block_items, 2);
    toulmin_spec *other = ip_list_spec("whitelist", other_items, 1);
    rule_case cases[] = {
        {"IPListSpec in list", {ip, block}, 2, 1, false},
        {"IPListSpec not in list", {other, ip}, 2, -1, false},
        {"in list in list", {ip, in_v("list", strings(one, 1))}, 2, 1, false},
        {"in list empty", {ip, in_v("list", toulmin_value_list())}, 2, -1, false},
        {"list missing", {ip}, 1, -1, true},
        {"client-ip missing", {block}, 1, -1, true},
        {"client-ip wrong type", {block, in_p("client-ip", "badIP")}, 2, -1, true},
    };
    RUN_CASES(tangostd_policy_is_ip_in_list, ctx, cases);
    free_pool();
    toulmin_map_context_destroy(ctx);
}

/* TestIsOwnerRule */
static void test_is_owner_rule(void) {
    toulmin_context *ctx = ctx_new();
    set(ctx, "user", user_value(&user_u1));
    set(ctx, "userID", toulmin_value_string("u1"));
    set(ctx, "resourceOwner", toulmin_value_string("u1"));
    set(ctx, "otherOwner", toulmin_value_string("u2"));
    toulmin_spec *user = in_p("user", "user"), *user_id = in_p("user-id", "userID");
    toulmin_spec *owner = in_p("resource-owner", "resourceOwner"), *other = in_p("resource-owner", "otherOwner");
    rule_case cases[] = {
        {"owner", {owner_spec(), user, user_id, owner}, 4, 1, false},
        {"not owner", {user, user_id, other}, 3, -1, false},
        {"no user", {user_id, owner}, 2, -1, false},
        {"user-id missing", {user, owner}, 2, -1, true},
        {"resource-owner missing", {user, user_id}, 2, -1, true},
    };
    RUN_CASES(tangostd_policy_is_owner, ctx, cases);
    free_pool();
    toulmin_map_context_destroy(ctx);
}

/* TestIsRateLimitedRule */
static void test_is_rate_limited_rule(void) {
    toulmin_context *ctx = ctx_new();
    set(ctx, "rateLimiter", limiter_value());
    set(ctx, "badLimiter", toulmin_value_string("not-a-limiter"));
    toulmin_spec *limiter = in_p("rate-limiter", "rateLimiter");
    rule_case cases[] = {
        {"limited", {limiter, in_s("client-ip", "1.2.3.4")}, 2, 1, false},
        {"not limited", {limiter, in_s("client-ip", "5.6.7.8")}, 2, -1, false},
        {"limiter missing", {in_s("client-ip", "1.2.3.4")}, 1, -1, false},
        {"limiter wrong type", {in_p("rate-limiter", "badLimiter")}, 1, -1, true},
        {"client-ip missing", {limiter}, 1, -1, true},
    };
    RUN_CASES(tangostd_policy_is_rate_limited, ctx, cases);
    free_pool();
    toulmin_map_context_destroy(ctx);
}

/* TestSameIP */
static void test_same_ip(void) {
    struct { const char *a, *b; bool want; } cases[] = {
        {"10.0.0.1", "10.0.0.1", true},
        {"10.0.0.1", "::ffff:10.0.0.1", true},
        {"2001:DB8::1", "2001:db8::1", true},
        {"10.0.0.1", "10.0.0.2", false},
        {"", "", false},
        {"10.0.0.1", "", false},
        {"localhost", "localhost", true},
        {"localhost", "127.0.0.1", false},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        bool got = tangostd__policy_same_ip(cases[i].a, cases[i].b);
        if (got != cases[i].want) fprintf(stderr, "sameIP(%s, %s) = %d\n", cases[i].a, cases[i].b, got);
        ASSERT_TRUE(got == cases[i].want);
    }
    toulmin_context *ctx = ctx_new();
    const char *ten[] = {"10.0.0.1"};
    toulmin_spec *s1[2] = {ip_list_spec("block", ten, 1), in_s("client-ip", "::ffff:10.0.0.1")};
    ASSERT_TRUE(call(tangostd_policy_is_ip_in_list, ctx, s1, 2, NULL) == 1);
    const char *empty[] = {""};
    toulmin_spec *s2[2] = {in_v("list", strings(empty, 1)), in_s("client-ip", "")};
    ASSERT_TRUE(call(tangostd_policy_is_ip_in_list, ctx, s2, 2, NULL) == -1);
    free_pool();
    toulmin_map_context_destroy(ctx);
}

/* TestScalarArg */
static void test_scalar_arg(void) {
    toulmin_context *ctx = ctx_new();
    const char *a[] = {"a"};
    struct { const char *name; toulmin_spec *spec; const char *want; bool want_err; } cases[] = {
        {"missing", NULL, NULL, true},
        {"nil", in_v("id", NULL), "", false},
        {"not scalar", in_v("id", strings(a, 1)), NULL, true},
        {"string", in_s("id", "u1"), "u1", false},
        {"int64", in_i("id", 5), "5", false},
        {"json.Number", in_s("id", "5"), "5", false},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        char *got = NULL;
        size_t n = 0;
        toulmin_spec *specs[1] = {cases[i].spec};
        toulmin_error *e = tangostd__policy_scalar_arg(ctx, specs, cases[i].spec ? 1 : 0, "id", &got, &n);
        bool ok = (e != NULL) == cases[i].want_err && (cases[i].want ? got && strcmp(got, cases[i].want) == 0 : !got);
        if (!ok) fprintf(stderr, "scalarArg %s: got %s, err %s\n", cases[i].name, got ? got : "(null)", toulmin_error_message(e));
        ASSERT_TRUE(ok);
        free(got);
        toulmin_error_free(e);
    }
    free_pool();
    toulmin_map_context_destroy(ctx);
}

/* TestScalarForm */
static void test_scalar_form(void) {
    static int dummy;
    struct { toulmin_value *in; const char *want; bool ok; } cases[] = {
        {toulmin_value_string("u1"), "u1", true},
        {toulmin_value_string(""), "", true},
        {toulmin_value_string("admin"), "admin", true},          /* role("admin") */
        {toulmin_value_string("42"), "42", true},                /* json.Number("42") */
        {toulmin_value_int(5), "5", true},                       /* int */
        {toulmin_value_int(-5), "-5", true},                     /* int8 */
        {toulmin_value_int(INT64_C(9007199254740993)), "9007199254740993", true},
        {toulmin_value_int(7), "7", true},                       /* userID(7) */
        {toulmin_value_float(0.1), "0.1", true},                 /* float32(0.1) */
        {toulmin_value_float(1234567), "1234567", true},
        {toulmin_value_float(5.5), "5.5", true},
        {NULL, NULL, false},                                      /* nil */
        {toulmin_value_bool(true), NULL, false},
        {toulmin_value_list(), NULL, false},                      /* []string{"5"} */
        {toulmin_value_ptr("struct {}", &dummy, NULL), NULL, false},
        {toulmin_value_ptr("*int64", &dummy, NULL), NULL, false}, /* new(int64) */
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        char *got = NULL;
        size_t n = 0;
        bool ok = tangostd__policy_scalar_form(cases[i].in, &got, &n);
        bool pass = ok == cases[i].ok && (cases[i].want ? got && strcmp(got, cases[i].want) == 0 : !got);
        if (!pass) fprintf(stderr, "scalarForm case %zu: got %s,%d\n", i, got ? got : "(null)", ok);
        ASSERT_TRUE(pass);
        free(got);
        toulmin_value_release(cases[i].in);
    }
}

/* TestHasHeader_Branches */
static void test_has_header_branches(void) {
    /* no header name */
    toulmin_context *ctx = ctx_new();
    toulmin_value *h = toulmin_value_map();
    toulmin_value_map_set(h, "X-Internal-Token", toulmin_value_string("secret"));
    set(ctx, "headers", h);
    toulmin_spec *headers = in_p("headers", "headers");
    int kind;
    toulmin_spec *s1[1] = {headers};
    ASSERT_TRUE(call(tangostd_policy_has_header, ctx, s1, 1, &kind) == -1);
    ASSERT_TRUE(kind == 1);
    toulmin_map_context_destroy(ctx);

    /* headers wrong type */
    ctx = ctx_new();
    set(ctx, "headers", toulmin_value_string("not-a-map"));
    toulmin_spec *s2[2] = {headers, header_spec("X-Internal-Token")};
    ASSERT_TRUE(call(tangostd_policy_has_header, ctx, s2, 2, NULL) == -1);
    toulmin_map_context_destroy(ctx);

    /* headers missing */
    ctx = ctx_new();
    ASSERT_TRUE(call(tangostd_policy_has_header, ctx, s2, 2, NULL) == -1);
    toulmin_map_context_destroy(ctx);
    free_pool();
}

/* TestHasHeader */
static void test_has_header(void) {
    struct { const char *name, *value; const char *header; double want; } cases[] = {
        {"has token", "secret", "X-Internal-Token", 1},
        {"no token", NULL, "X-Internal-Token", -1},
        {"empty token", "", "X-Internal-Token", -1},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        toulmin_context *ctx = ctx_new();
        toulmin_value *h = toulmin_value_map();
        if (cases[i].value) toulmin_value_map_set(h, "X-Internal-Token", toulmin_value_string(cases[i].value));
        set(ctx, "headers", h);
        toulmin_spec *specs[2] = {in_p("headers", "headers"), header_spec(cases[i].header)};
        ASSERT_TRUE(call(tangostd_policy_has_header, ctx, specs, 2, NULL) == cases[i].want);
        toulmin_map_context_destroy(ctx);
    }
    free_pool();
}

/* TestHeaderSpec_SpecName / TestIPListSpec_SpecName / TestOwnerSpec_SpecName / TestRoleSpec_SpecName */
static void test_spec_names(void) {
    tangostd_policy_header_spec *h = tangostd_policy_new_header_spec(NULL);
    tangostd_policy_ip_list_spec *l = tangostd_policy_new_ip_list_spec(NULL, NULL, 0);
    tangostd_policy_owner_spec *o = tangostd_policy_new_owner_spec();
    tangostd_policy_role_spec *r = tangostd_policy_new_role_spec(NULL);
    ASSERT_STR_EQ(tangostd_policy_header_spec_spec_name(h), "HeaderSpec");
    ASSERT_STR_EQ(tangostd_policy_ip_list_spec_spec_name(l), "IPListSpec");
    ASSERT_STR_EQ(tangostd_policy_owner_spec_spec_name(o), "OwnerSpec");
    ASSERT_STR_EQ(tangostd_policy_role_spec_spec_name(r), "RoleSpec");
    ASSERT_STR_EQ(h->base.name(&h->base), "HeaderSpec");
    ASSERT_STR_EQ(l->base.name(&l->base), "IPListSpec");
    ASSERT_STR_EQ(o->base.name(&o->base), "OwnerSpec");
    ASSERT_STR_EQ(r->base.name(&r->base), "RoleSpec");
    tangostd_policy_spec_free(&h->base);
    tangostd_policy_spec_free(&l->base);
    tangostd_policy_spec_free(&o->base);
    tangostd_policy_spec_free(&r->base);
}

/* TestHeaderSpec_Validate / TestIPListSpec_Validate / TestOwnerSpec_Validate / TestRoleSpec_Validate */
static void test_spec_validate(void) {
    tangostd_policy_header_spec *h0 = tangostd_policy_new_header_spec(""), *h1 = tangostd_policy_new_header_spec("X-Test");
    toulmin_error *e = tangostd_policy_header_spec_validate(h0);
    ASSERT_STR_EQ(toulmin_error_message(e), "HeaderSpec: header is required");
    toulmin_error_free(e);
    ASSERT_NULL(tangostd_policy_header_spec_validate(h1));
    ASSERT_TRUE(h0->base.validate(&h0->base) != TOULMIN_OK);
    ASSERT_TRUE(h1->base.validate(&h1->base) == TOULMIN_OK);

    tangostd_policy_ip_list_spec *l0 = tangostd_policy_new_ip_list_spec("", NULL, 0);
    tangostd_policy_ip_list_spec *l1 = tangostd_policy_new_ip_list_spec("blocklist", NULL, 0);
    e = tangostd_policy_ip_list_spec_validate(l0);
    ASSERT_STR_EQ(toulmin_error_message(e), "IPListSpec: Purpose is required");
    toulmin_error_free(e);
    ASSERT_NULL(tangostd_policy_ip_list_spec_validate(l1));

    tangostd_policy_owner_spec *o = tangostd_policy_new_owner_spec();
    ASSERT_NULL(tangostd_policy_owner_spec_validate(o));

    tangostd_policy_role_spec *r0 = tangostd_policy_new_role_spec(""), *r1 = tangostd_policy_new_role_spec("admin");
    e = tangostd_policy_role_spec_validate(r0);
    ASSERT_STR_EQ(toulmin_error_message(e), "RoleSpec: Role is required");
    toulmin_error_free(e);
    ASSERT_NULL(tangostd_policy_role_spec_validate(r1));

    /* 규칙 ID 정체성(Go ruleID: SpecName + json.Marshal) */
    const char *items[] = {"1.2.3.4"};
    tangostd_policy_ip_list_spec *l2 = tangostd_policy_new_ip_list_spec("blocklist", items, 1);
    ASSERT_STR_EQ(l2->base.id(&l2->base), "IPListSpec{\"Purpose\":\"blocklist\",\"List\":[\"1.2.3.4\"]}");
    ASSERT_STR_EQ(l1->base.id(&l1->base), "IPListSpec{\"Purpose\":\"blocklist\",\"List\":null}");
    ASSERT_STR_EQ(h1->base.id(&h1->base), "HeaderSpec{\"Header\":\"X-Test\"}");
    ASSERT_STR_EQ(r1->base.id(&r1->base), "RoleSpec{\"Role\":\"admin\"}");
    ASSERT_STR_EQ(o->base.id(&o->base), "OwnerSpec{}");

    toulmin_spec *all[] = {&h0->base, &h1->base, &l0->base, &l1->base, &l2->base, &o->base, &r0->base, &r1->base};
    for (size_t i = 0; i < sizeof all / sizeof all[0]; i++) tangostd_policy_spec_free(all[i]);
}

/* TestIsAuthenticated / TestIsAuthenticated_UserUnset */
static void test_is_authenticated(void) {
    toulmin_value *users[2] = {user_value(&user_u1), toulmin_value_nil()};
    double want[2] = {1, -1};
    toulmin_spec *specs[1] = {in_p("user", "user")};
    for (size_t i = 0; i < 2; i++) {
        toulmin_context *ctx = ctx_new();
        set(ctx, "user", users[i]);
        ASSERT_TRUE(call(tangostd_policy_is_authenticated, ctx, specs, 1, NULL) == want[i]);
        toulmin_map_context_destroy(ctx);
    }
    toulmin_context *ctx = ctx_new();
    int kind;
    ASSERT_TRUE(call(tangostd_policy_is_authenticated, ctx, specs, 1, &kind) == -1);
    ASSERT_TRUE(kind == 0);
    toulmin_map_context_destroy(ctx);
    free_pool();
}

/* TestIsInRole_EmptySpecs */
static void test_is_in_role_empty_specs(void) {
    static test_user admin = {"", "admin", ""};
    toulmin_context *ctx = ctx_new();
    set(ctx, "user", user_value(&admin));
    set(ctx, "role", toulmin_value_string("admin"));
    toulmin_spec *specs[2] = {in_p("user", "user"), in_p("user-role", "role")};
    int kind;
    ASSERT_TRUE(call(tangostd_policy_is_in_role, ctx, specs, 2, &kind) == -1);
    ASSERT_TRUE(kind == 1);
    toulmin_map_context_destroy(ctx);
    free_pool();
}

/* TestIsInRole */
static void test_is_in_role(void) {
    static test_user admin = {"", "admin", ""}, plain = {"", "user", ""};
    struct { test_user *user; const char *role, *ctx_role; double want; } cases[] = {
        {&admin, "admin", "admin", 1},
        {&plain, "admin", "user", -1},
        {NULL, "admin", "", -1},
    };
    toulmin_spec *user = in_p("user", "user"), *user_role = in_p("user-role", "role");
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        toulmin_context *ctx = ctx_new();
        set(ctx, "user", cases[i].user ? user_value(cases[i].user) : toulmin_value_nil());
        set(ctx, "role", toulmin_value_string(cases[i].ctx_role));
        toulmin_spec *specs[3] = {user, user_role, role_spec(cases[i].role)};
        ASSERT_TRUE(call(tangostd_policy_is_in_role, ctx, specs, 3, NULL) == cases[i].want);
        toulmin_map_context_destroy(ctx);
    }
    free_pool();
}

/* TestIsInRole_ValueTypes */
static void test_is_in_role_value_types(void) {
    toulmin_context *ctx = ctx_new();
    toulmin_spec *user = in_v("user", user_value(&user_u1));
    struct { const char *name; toulmin_value *have, *want; const char *spec; bool has_spec; double result; } cases[] = {
        {"int64 = string", toulmin_value_int(2), toulmin_value_string("2"), NULL, false, 1},
        {"int = json.Number", toulmin_value_int(2), toulmin_value_string("2"), NULL, false, 1},
        {"int64 = RoleSpec", toulmin_value_int(2), NULL, "2", true, 1},
        {"string = string", toulmin_value_string("admin"), toulmin_value_string("admin"), NULL, false, 1},
        {"int64 != other string", toulmin_value_int(2), toulmin_value_string("3"), NULL, false, -1},
        {"name != number", toulmin_value_string("admin"), toulmin_value_int(1), NULL, false, -1},
        {"empty both", toulmin_value_string(""), toulmin_value_string(""), NULL, false, -1},
        {"empty RoleSpec", toulmin_value_string(""), NULL, "", true, -1},
        {"nil user-role", NULL, toulmin_value_string("admin"), NULL, false, -1},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        toulmin_spec *specs[3] = {user, in_v("user-role", cases[i].have),
                                  cases[i].has_spec ? role_spec(cases[i].spec) : in_v("role", cases[i].want)};
        int kind;
        double got = call(tangostd_policy_is_in_role, ctx, specs, 3, &kind);
        if (got != cases[i].result || kind != 0) fprintf(stderr, "%s: got (%g, %d)\n", cases[i].name, got, kind);
        ASSERT_TRUE(got == cases[i].result && kind == 0);
    }
    free_pool();
    toulmin_map_context_destroy(ctx);
}

/* TestIsIPInList_Branches */
static void test_is_ip_in_list_branches(void) {
    toulmin_spec *ip = in_p("client-ip", "clientIP");
    const char *one[] = {"1.2.3.4"};
    toulmin_spec *list = ip_list_spec("blocklist", one, 1);

    toulmin_context *ctx = ctx_new();
    set(ctx, "clientIP", toulmin_value_string("1.2.3.4"));
    toulmin_spec *s1[1] = {ip};
    int kind;
    ASSERT_TRUE(call(tangostd_policy_is_ip_in_list, ctx, s1, 1, &kind) == -1);
    ASSERT_TRUE(kind == 1);
    toulmin_map_context_destroy(ctx);

    toulmin_spec *s2[2] = {ip, list};
    ctx = ctx_new();
    set(ctx, "clientIP", toulmin_value_int(12345));
    ASSERT_TRUE(call(tangostd_policy_is_ip_in_list, ctx, s2, 2, NULL) == -1);
    toulmin_map_context_destroy(ctx);

    ctx = ctx_new();
    ASSERT_TRUE(call(tangostd_policy_is_ip_in_list, ctx, s2, 2, NULL) == -1);
    toulmin_map_context_destroy(ctx);
    free_pool();
}

/* TestIsIPInList */
static void test_is_ip_in_list(void) {
    const char *b[] = {"1.2.3.4"}, *w[] = {"10.0.0.1"};
    toulmin_spec *blocklist = ip_list_spec("blocklist", b, 1), *whitelist = ip_list_spec("whitelist", w, 1);
    struct { const char *ip; toulmin_spec *list; double want; } cases[] = {
        {"1.2.3.4", blocklist, 1},
        {"5.6.7.8", blocklist, -1},
        {"10.0.0.1", whitelist, 1},
        {"5.6.7.8", whitelist, -1},
    };
    toulmin_spec *ip = in_p("client-ip", "clientIP");
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        toulmin_context *ctx = ctx_new();
        set(ctx, "clientIP", toulmin_value_string(cases[i].ip));
        toulmin_spec *specs[2] = {ip, cases[i].list};
        ASSERT_TRUE(call(tangostd_policy_is_ip_in_list, ctx, specs, 2, NULL) == cases[i].want);
        toulmin_map_context_destroy(ctx);
    }
    free_pool();
}

/* TestIsOwner_IDTypes — json.Number는 문자열로 넣는다 */
static void test_is_owner_id_types(void) {
    static test_user u5 = {"5", "", ""};
    toulmin_context *ctx = ctx_new();
    toulmin_spec *user = in_v("user", user_value(&u5));
    struct { const char *name; toulmin_value *id, *owner; double want; bool want_err; } cases[] = {
        {"int64 = int64", toulmin_value_int(5), toulmin_value_int(5), 1, false},
        {"int64 = string", toulmin_value_int(5), toulmin_value_string("5"), 1, false},
        {"string = int64", toulmin_value_string("5"), toulmin_value_int(5), 1, false},
        {"int64 = json.Number", toulmin_value_int(5), toulmin_value_string("5"), 1, false},
        {"json.Number = string", toulmin_value_string("5"), toulmin_value_string("5"), 1, false},
        {"int = int64", toulmin_value_int(5), toulmin_value_int(5), 1, false},
        {"int = string", toulmin_value_int(5), toulmin_value_string("5"), 1, false},
        {"int = json.Number", toulmin_value_int(5), toulmin_value_string("5"), 1, false},
        {"big int64 = string", toulmin_value_int(INT64_C(9007199254740993)), toulmin_value_string("9007199254740993"), 1, false},
        {"big int64 != neighbour json.Number", toulmin_value_int(INT64_C(9007199254740993)),
         toulmin_value_string("9007199254740992"), -1, false},
        {"int64 != other int64", toulmin_value_int(5), toulmin_value_int(6), -1, false},
        {"int64 != other string", toulmin_value_int(5), toulmin_value_string("6"), -1, false},
        {"int != other json.Number", toulmin_value_int(5), toulmin_value_string("6"), -1, false},
        {"string case differs", toulmin_value_string("u1"), toulmin_value_string("U1"), -1, false},
        {"leading zero is not 5", toulmin_value_int(5), toulmin_value_string("05"), -1, false},
        {"decimal text is not 5", toulmin_value_int(5), toulmin_value_string("5.0"), -1, false},
        {"exponent text is not 5", toulmin_value_int(5), toulmin_value_string("5e0"), -1, false},
        {"spaces are not trimmed", toulmin_value_int(5), toulmin_value_string(" 5"), -1, false},
        {"nil both", NULL, NULL, -1, false},
        {"empty both", toulmin_value_string(""), toulmin_value_string(""), -1, false},
        {"nil vs empty", NULL, toulmin_value_string(""), -1, false},
        {"nil vs 0", NULL, toulmin_value_int(0), -1, false},
        {"bool id", toulmin_value_bool(true), toulmin_value_string("true"), -1, true},
        {"bool owner", toulmin_value_string("true"), toulmin_value_bool(true), -1, true},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        toulmin_spec *specs[3] = {user, in_v("user-id", cases[i].id), in_v("resource-owner", cases[i].owner)};
        int kind;
        double got = call(tangostd_policy_is_owner, ctx, specs, 3, &kind);
        bool ok = got == cases[i].want && (kind == 1) == cases[i].want_err && (cases[i].want_err || kind == 0);
        if (!ok) fprintf(stderr, "%s: got (%g, %d)\n", cases[i].name, got, kind);
        ASSERT_TRUE(ok);
    }
    free_pool();
    toulmin_map_context_destroy(ctx);
}

/* TestIsOwner / TestIsOwner_UserUnset */
static void test_is_owner(void) {
    toulmin_spec *specs[4] = {owner_spec(), in_p("user", "user"), in_p("user-id", "userID"),
                              in_p("resource-owner", "resourceOwner")};
    struct { bool user; const char *user_id, *resource_owner; double want; } cases[] = {
        {true, "u1", "u1", 1},
        {true, "u1", "u2", -1},
        {false, "", "u1", -1},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        toulmin_context *ctx = ctx_new();
        set(ctx, "user", cases[i].user ? user_value(&user_u1) : toulmin_value_nil());
        set(ctx, "userID", toulmin_value_string(cases[i].user_id));
        set(ctx, "resourceOwner", toulmin_value_string(cases[i].resource_owner));
        ASSERT_TRUE(call(tangostd_policy_is_owner, ctx, specs, 4, NULL) == cases[i].want);
        toulmin_map_context_destroy(ctx);
    }
    toulmin_context *ctx = ctx_new();
    int kind;
    ASSERT_TRUE(call(tangostd_policy_is_owner, ctx, specs, 2, &kind) == -1);
    ASSERT_TRUE(kind == 0);
    toulmin_map_context_destroy(ctx);
    free_pool();
}

/* TestIsRateLimited_Branches */
static void test_is_rate_limited_branches(void) {
    toulmin_spec *specs[2] = {in_p("rate-limiter", "rateLimiter"), in_p("client-ip", "clientIP")};
    int kind;

    toulmin_context *ctx = ctx_new();
    set(ctx, "clientIP", toulmin_value_string("1.2.3.4"));
    set(ctx, "rateLimiter", toulmin_value_string("not-a-limiter"));
    ASSERT_TRUE(call(tangostd_policy_is_rate_limited, ctx, specs, 2, &kind) == -1);
    ASSERT_TRUE(kind == 1);
    toulmin_map_context_destroy(ctx);

    ctx = ctx_new();
    set(ctx, "clientIP", toulmin_value_string("1.2.3.4"));
    ASSERT_TRUE(call(tangostd_policy_is_rate_limited, ctx, specs, 2, &kind) == -1);
    ASSERT_TRUE(kind == 0);
    toulmin_map_context_destroy(ctx);

    ctx = ctx_new();
    set(ctx, "rateLimiter", limiter_value());
    set(ctx, "clientIP", toulmin_value_int(12345));
    ASSERT_TRUE(call(tangostd_policy_is_rate_limited, ctx, specs, 2, NULL) == -1);
    toulmin_map_context_destroy(ctx);
    free_pool();
}

/* TestIsRateLimited */
static void test_is_rate_limited(void) {
    toulmin_spec *specs[2] = {in_p("rate-limiter", "rateLimiter"), in_p("client-ip", "clientIP")};
    struct { const char *ip; double want; } cases[] = {{"1.2.3.4", 1}, {"5.6.7.8", -1}};
    for (size_t i = 0; i < 2; i++) {
        toulmin_context *ctx = ctx_new();
        set(ctx, "clientIP", toulmin_value_string(cases[i].ip));
        set(ctx, "rateLimiter", limiter_value());
        ASSERT_TRUE(call(tangostd_policy_is_rate_limited, ctx, specs, 2, NULL) == cases[i].want);
        toulmin_map_context_destroy(ctx);
    }
    free_pool();
}

/* TestTypedNilUser — 형 있는 nil 포인터는 데이터가 NULL인 PTR 값(nil 맵은 C 값 모형에 없어 뺐다) */
static void test_typed_nil_user(void) {
    toulmin_context *ctx = ctx_new();
    toulmin_spec *s1[1] = {in_v("user", toulmin_value_ptr("*policy.nilUserClaims", NULL, NULL))};
    ASSERT_TRUE(call(tangostd_policy_is_authenticated, ctx, s1, 1, NULL) == -1);
    toulmin_spec *s2[3] = {s1[0], in_s("user-role", "admin"), in_s("role", "admin")};
    ASSERT_TRUE(call(tangostd_policy_is_in_role, ctx, s2, 3, NULL) == -1);
    toulmin_spec *s3[3] = {s1[0], in_s("user-id", "1"), in_s("resource-owner", "1")};
    ASSERT_TRUE(call(tangostd_policy_is_owner, ctx, s3, 3, NULL) == -1);

    static int claims;
    toulmin_spec *real = in_v("user", toulmin_value_ptr("*policy.nilUserClaims", &claims, NULL));
    toulmin_spec *s4[1] = {real};
    ASSERT_TRUE(call(tangostd_policy_is_authenticated, ctx, s4, 1, NULL) == 1);
    toulmin_spec *s5[3] = {real, s3[1], s3[2]};
    ASSERT_TRUE(call(tangostd_policy_is_owner, ctx, s5, 3, NULL) == 1);

    ASSERT_TRUE(tangostd__policy_is_nil_value(NULL));
    toulmin_value *zero = toulmin_value_int(0);
    ASSERT_FALSE(tangostd__policy_is_nil_value(zero));
    toulmin_value_release(zero);
    free_pool();
    toulmin_map_context_destroy(ctx);
}

void run_tests(void) {
    test_funcs();
    test_has_header_rule();
    test_is_authenticated_rule();
    test_is_in_role_rule();
    test_is_ip_in_list_rule();
    test_is_owner_rule();
    test_is_rate_limited_rule();
    test_same_ip();
    test_scalar_arg();
    test_scalar_form();
    test_has_header_branches();
    test_has_header();
    test_spec_names();
    test_spec_validate();
    test_is_authenticated();
    test_is_in_role_empty_specs();
    test_is_in_role();
    test_is_in_role_value_types();
    test_is_ip_in_list_branches();
    test_is_ip_in_list();
    test_is_owner_id_types();
    test_is_owner();
    test_is_rate_limited_branches();
    test_is_rate_limited();
    test_typed_nil_user();
}
