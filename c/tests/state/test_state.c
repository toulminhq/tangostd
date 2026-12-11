#define _POSIX_C_SOURCE 200809L
#include <tangostd/state.h>

#include "../../src/state/state_internal.h"
#include "../../src/internal/internal.h"

#include "test.h"

#include <stdlib.h>

#define HOUR_NS (3600LL * 1000000000LL)

static toulmin_spec *in_path(const char *name, const char *key) {
    const char *p[1] = {key};
    return toulmin_in_spec_path(name, p, 1);
}
static toulmin_spec *in_val(const char *name, toulmin_value *v) { return toulmin_in_spec_value(name, v); }
static toulmin_spec *in_str(const char *name, const char *s) { return in_val(name, toulmin_value_string(s)); }

static toulmin_context *new_ctx(void) {
    toulmin_context *ctx = toulmin_map_context_create();
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    return ctx;
}

static void free_specs(toulmin_spec **s, size_t n) {
    for (size_t i = 0; i < n; i++) toulmin_spec_free(s[i]);
}

/* rule을 불러 (verdict, 근거가 오류인가, 근거가 nil인가)를 기대값과 맞춘다. 근거는 놓는다. */
static bool rule_case(toulmin_verdict_func fn, toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                      double want, bool want_err) {
    double v = 0;
    void *ev = NULL;
    toulmin_status st = fn(ctx, specs, n, NULL, &v, &ev);
    bool is_err = ev && toulmin_value_kind_of(ev) == TOULMIN_VALUE_ERROR;
    bool ok = st == TOULMIN_OK && v == want && is_err == want_err && (want_err || ev == NULL);
    toulmin_value_release(ev);
    return ok;
}

static toulmin_status always_true(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data,
                                  double *out_verdict, void **out_evidence) {
    (void)ctx, (void)specs, (void)n_specs, (void)user_data;
    *out_verdict = 1;
    *out_evidence = NULL;
    return TOULMIN_OK;
}
/* isAdmin / isAuth — 시험 도우미 stub (Go is_admin_test.go, is_auth_test.go) */
static toulmin_status is_admin(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data,
                               double *out_verdict, void **out_evidence) {
    return always_true(ctx, specs, n_specs, user_data, out_verdict, out_evidence);
}
static toulmin_status is_auth(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data,
                              double *out_verdict, void **out_evidence) {
    return always_true(ctx, specs, n_specs, user_data, out_verdict, out_evidence);
}
static toulmin_status cycle_a(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data,
                              double *out_verdict, void **out_evidence) {
    return always_true(ctx, specs, n_specs, user_data, out_verdict, out_evidence);
}
static toulmin_status cycle_b(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data,
                              double *out_verdict, void **out_evidence) {
    return always_true(ctx, specs, n_specs, user_data, out_verdict, out_evidence);
}

static toulmin_graph *new_graph(const char *name) {
    toulmin_graph *g = toulmin_graph_create(name);
    toulmin_graph_set_evidence_destructor(g, toulmin_value_release);
    return g;
}

/* g.Rule(IsCurrentState).With(in from).With(in current-state). 만든 spec 둘을 s에 돌려준다. */
static void add_current_state_rule(toulmin_graph *g, toulmin_spec *s[2]) {
    s[0] = in_path("from", "from");
    s[1] = in_path("current-state", "currentState");
    toulmin_rule *r = toulmin_graph_rule_verdict(g, tangostd_state_is_current_state, NULL);
    toulmin_rule_with(toulmin_rule_with(r, s[0]), s[1]);
}

/* TestFuncs */
static void test_funcs(void) {
    toulmin_error *e = toulmin_registry_check(&tangostd_state_funcs, "src/state");
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    toulmin_error_free(e);
}

/* TestMermaid */
static void test_mermaid(void) {
    tangostd_state_machine *m = tangostd_state_new_machine();
    toulmin_graph *g1 = new_graph("proposal:accept");
    toulmin_graph_rule_verdict(g1, tangostd_state_is_current_state, NULL);
    tangostd_state_machine_add(m, "pending", "accept", "accepted", g1);
    toulmin_graph *g2 = new_graph("proposal:reject");
    toulmin_graph_rule_verdict(g2, tangostd_state_is_current_state, NULL);
    tangostd_state_machine_add(m, "pending", "reject", "rejected", g2);

    char *d = tangostd_state_machine_mermaid(m);
    ASSERT_TRUE(d && strstr(d, "stateDiagram-v2"));
    ASSERT_TRUE(d && strstr(d, "pending --> accepted : accept"));
    ASSERT_TRUE(d && strstr(d, "pending --> rejected : reject"));
    /* Go 출력과 글자까지 같다 */
    ASSERT_STR_EQ(d, "stateDiagram-v2\n"
                     "    pending --> accepted : accept\n"
                     "    pending --> rejected : reject\n");
    free(d);
    tangostd_state_machine_free(m);
    toulmin_graph_destroy(g1);
    toulmin_graph_destroy(g2);
}

/* TestMermaid_Empty */
static void test_mermaid_empty(void) {
    tangostd_state_machine *m = tangostd_state_new_machine();
    char *d = tangostd_state_machine_mermaid(m);
    ASSERT_STR_EQ(d, "stateDiagram-v2\n");
    free(d);
    tangostd_state_machine_free(m);
}

/* TestIsCurrentStateRule */
static void test_is_current_state_rule(void) {
    toulmin_context *ctx = new_ctx();
    ctx->set(ctx, "from", toulmin_value_string("pending"));
    ctx->set(ctx, "currentState", toulmin_value_string("pending"));
    toulmin_spec *from = in_path("from", "from");
    toulmin_spec *current = in_path("current-state", "currentState");
    toulmin_spec *draft = in_str("from", "draft");
    toulmin_spec *match[] = {from, current}, *mismatch[] = {draft, current}, *no_from[] = {current},
                 *no_current[] = {from};
    ASSERT_TRUE(rule_case(tangostd_state_is_current_state, ctx, match, 2, 1, false));
    ASSERT_TRUE(rule_case(tangostd_state_is_current_state, ctx, mismatch, 2, -1, false));
    ASSERT_TRUE(rule_case(tangostd_state_is_current_state, ctx, no_from, 1, -1, true));
    ASSERT_TRUE(rule_case(tangostd_state_is_current_state, ctx, no_current, 1, -1, true));
    toulmin_spec *all[] = {from, current, draft};
    free_specs(all, 3);
    toulmin_map_context_destroy(ctx);
}

/* TestIsExpiredRule */
static void test_is_expired_rule(void) {
    int64_t now = tangostd__now();
    int64_t past = now - HOUR_NS, future = now + HOUR_NS;
    toulmin_context *ctx = new_ctx();
    /* Go testResource{ExpiresAt: past} — C 값에는 구조체가 없으므로 맵 {"ExpiresAt": past} */
    toulmin_value *res = toulmin_value_map();
    toulmin_value_map_set(res, "ExpiresAt", toulmin_value_time(past));
    ctx->set(ctx, "resource", res);

    tangostd_state_expiry_spec es_past, es_future;
    tangostd_state_expiry_spec_init(&es_past, past);
    tangostd_state_expiry_spec_init(&es_future, future);
    toulmin_spec *in_from = in_str("from", "x");
    toulmin_spec *in_past = in_val("expires-at", toulmin_value_time(past));
    toulmin_spec *in_future = in_val("expires-at", toulmin_value_time(future));
    const char *p[2] = {"resource", "ExpiresAt"};
    toulmin_spec *in_ctx = toulmin_in_spec_path("expires-at", p, 2);
    toulmin_spec *in_wrong = in_str("expires-at", "tomorrow");

    toulmin_spec *c1[] = {in_from, &es_past.base};
    toulmin_spec *c2[] = {&es_future.base};
    toulmin_spec *c3[] = {in_past, &es_future.base};
    toulmin_spec *c4[] = {in_ctx};
    toulmin_spec *c5[] = {in_future};
    toulmin_spec *c7[] = {in_wrong};
    ASSERT_TRUE(rule_case(tangostd_state_is_expired, ctx, c1, 2, 1, false));   /* ExpirySpec past */
    ASSERT_TRUE(rule_case(tangostd_state_is_expired, ctx, c2, 1, -1, false));  /* ExpirySpec future */
    ASSERT_TRUE(rule_case(tangostd_state_is_expired, ctx, c3, 2, -1, false));  /* ExpirySpec wins over input */
    ASSERT_TRUE(rule_case(tangostd_state_is_expired, ctx, c4, 1, 1, false));   /* in expires-at from ctx path */
    ASSERT_TRUE(rule_case(tangostd_state_is_expired, ctx, c5, 1, -1, false));  /* in expires-at future */
    ASSERT_TRUE(rule_case(tangostd_state_is_expired, ctx, NULL, 0, -1, true)); /* expires-at missing */
    ASSERT_TRUE(rule_case(tangostd_state_is_expired, ctx, c7, 1, -1, true));   /* expires-at wrong type */
    toulmin_spec *all[] = {in_from, in_past, in_future, in_ctx, in_wrong};
    free_specs(all, 5);
    toulmin_map_context_destroy(ctx);
}

/* TestIsOwnerRule */
static void test_is_owner_rule(void) {
    toulmin_context *ctx = new_ctx();
    ctx->set(ctx, "userID", toulmin_value_string("u1"));
    ctx->set(ctx, "resourceOwnerID", toulmin_value_string("u1"));
    toulmin_spec *user_id = in_path("user-id", "userID");
    toulmin_spec *owner = in_path("resource-owner-id", "resourceOwnerID");
    toulmin_spec *u2 = in_str("resource-owner-id", "u2");
    tangostd_state_owner_spec os;
    tangostd_state_owner_spec_init(&os);
    toulmin_spec *c1[] = {&os.base, user_id, owner}, *c2[] = {user_id, u2}, *c3[] = {owner}, *c4[] = {user_id};
    ASSERT_TRUE(rule_case(tangostd_state_is_owner, ctx, c1, 3, 1, false));
    ASSERT_TRUE(rule_case(tangostd_state_is_owner, ctx, c2, 2, -1, false));
    ASSERT_TRUE(rule_case(tangostd_state_is_owner, ctx, c3, 1, -1, true));
    ASSERT_TRUE(rule_case(tangostd_state_is_owner, ctx, c4, 1, -1, true));
    toulmin_spec *all[] = {user_id, owner, u2};
    free_specs(all, 3);
    toulmin_map_context_destroy(ctx);
}

/* TestScalarArg */
static void test_scalar_arg(void) {
    struct { const char *name; toulmin_value *v; bool has; const char *want; bool want_err; } cases[] = {
        {"missing", NULL, false, NULL, true},
        {"nil", NULL, true, "", false},
        {"not scalar", NULL, true, NULL, true},
        {"string", NULL, true, "u1", false},
        {"int64", NULL, true, "5", false},
        {"json.Number", NULL, true, "5", false},
    };
    toulmin_value *list = toulmin_value_list();
    toulmin_value_list_append(list, toulmin_value_string("a"));
    cases[2].v = list;
    cases[3].v = toulmin_value_string("u1");
    cases[4].v = toulmin_value_int(5);
    cases[5].v = toulmin_value_string("5"); /* json.Number은 C에서 문자열 */
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        toulmin_context *ctx = new_ctx();
        toulmin_spec *s = cases[i].has ? in_val("id", cases[i].v) : NULL;
        char *got = NULL;
        toulmin_error *err = tangostd__state_scalar_arg(ctx, &s, s ? 1 : 0, "id", &got);
        bool ok = (err != NULL) == cases[i].want_err &&
                  (cases[i].want_err ? got == NULL : tangostd_test_str_eq(got, cases[i].want));
        if (!ok) fprintf(stderr, "scalarArg %s: got %s err %s\n", cases[i].name, got ? got : "(null)",
                         toulmin_error_message(err));
        ASSERT_TRUE(ok);
        free(got);
        toulmin_error_free(err);
        toulmin_spec_free(s);
        toulmin_map_context_destroy(ctx);
    }
}

/* TestScalarForm */
static void test_scalar_form(void) {
    struct { toulmin_value *in; const char *want; bool ok; } cases[] = {
        {toulmin_value_string("u1"), "u1", true},
        {toulmin_value_string(""), "", true},
        {toulmin_value_string("admin"), "admin", true}, /* role("admin") */
        {toulmin_value_string("42"), "42", true},       /* json.Number("42") */
        {toulmin_value_int(5), "5", true},
        {toulmin_value_int(-5), "-5", true},
        {toulmin_value_int(9007199254740993LL), "9007199254740993", true},
        {toulmin_value_int(7), "7", true},              /* userID(7) */
        {toulmin_value_float(1234567), "1234567", true},
        {toulmin_value_float(5.5), "5.5", true},
        {toulmin_value_float(0.1), "0.1", true},
        {NULL, NULL, false},                            /* nil */
        {toulmin_value_nil(), NULL, false},
        {toulmin_value_bool(true), NULL, false},
        {toulmin_value_list(), NULL, false},            /* []string{"5"} 꼴 */
        {toulmin_value_map(), NULL, false},             /* struct{}{} 꼴 */
        {toulmin_value_ptr("*int64", NULL, NULL), NULL, false}, /* new(int64) */
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        char *got = NULL;
        bool ok = tangostd__state_scalar_form(cases[i].in, &got);
        bool pass = ok == cases[i].ok && (ok ? tangostd_test_str_eq(got, cases[i].want) : got == NULL);
        if (!pass) fprintf(stderr, "scalarForm case %zu: got %s,%d\n", i, got ? got : "(null)", ok);
        ASSERT_TRUE(pass);
        free(got);
        toulmin_value_release(cases[i].in);
    }
}

/* TestBuildStateContext */
static void test_build_state_context(void) {
    tangostd_state_transition_request req = {"draft", "published", "publish"};
    toulmin_value *user = toulmin_value_string("alice");
    toulmin_value *resource = toulmin_value_string("doc-1");
    toulmin_value *md = toulmin_value_map();
    toulmin_value_map_set(md, "k", toulmin_value_string("v"));
    tangostd_state_transition_context tc = {"draft", user, resource, md, "u-1", "u-1"};
    toulmin_context *ctx = tangostd__state_build_state_context(&req, &tc);
    struct { const char *key; const char *want; } cases[] = {
        {"from", "draft"}, {"to", "published"}, {"event", "publish"}, {"currentState", "draft"},
        {"user", "alice"}, {"resource", "doc-1"}, {"userID", "u-1"}, {"resourceOwnerID", "u-1"},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        toulmin_value *v = ctx->get(ctx, cases[i].key);
        ASSERT_NOT_NULL(v);
        ASSERT_STR_EQ(toulmin_value_as_string(v, NULL), cases[i].want);
    }
    ASSERT_PTR_EQ(ctx->get(ctx, "user"), user);
    ASSERT_PTR_EQ(ctx->get(ctx, "resource"), resource);
    toulmin_value *got_md = ctx->get(ctx, "metadata"), *k = NULL;
    ASSERT_TRUE(got_md && toulmin_value_map_get(got_md, "k", &k));
    ASSERT_STR_EQ(toulmin_value_as_string(k, NULL), "v");
    toulmin_map_context_destroy(ctx);
    toulmin_value_release(user);
    toulmin_value_release(resource);
    toulmin_value_release(md);
}

/* TestExpirySpec_SpecName / TestExpirySpec_Validate / TestOwnerSpec_SpecName / TestOwnerSpec_Validate */
static void test_spec_name_validate(void) {
    tangostd_state_expiry_spec es;
    tangostd_state_owner_spec os;
    tangostd_state_expiry_spec_init(&es, 0);
    tangostd_state_owner_spec_init(&os);
    ASSERT_STR_EQ(es.base.name(&es.base), "ExpirySpec");
    ASSERT_TRUE(es.base.validate(&es.base) == TOULMIN_OK);
    ASSERT_STR_EQ(os.base.name(&os.base), "OwnerSpec");
    ASSERT_TRUE(os.base.validate(&os.base) == TOULMIN_OK);
}

/* TestIsCurrentState_MissingKey */
static void test_is_current_state_missing_key(void) {
    toulmin_context *ctx = new_ctx();
    toulmin_spec *s[] = {in_path("from", "from"), in_path("current-state", "currentState")};
    ASSERT_TRUE(rule_case(tangostd_state_is_current_state, ctx, s, 2, -1, true));
    free_specs(s, 2);
    toulmin_map_context_destroy(ctx);
}

/* TestIsCurrentState */
static void test_is_current_state(void) {
    toulmin_spec *s[] = {in_path("from", "from"), in_path("current-state", "currentState")};
    struct { const char *from, *current; double want; } cases[] = {
        {"pending", "pending", 1}, {"pending", "accepted", -1},
    };
    for (size_t i = 0; i < 2; i++) {
        toulmin_context *ctx = new_ctx();
        ctx->set(ctx, "from", toulmin_value_string(cases[i].from));
        ctx->set(ctx, "currentState", toulmin_value_string(cases[i].current));
        double v = 0;
        void *ev = NULL;
        tangostd_state_is_current_state(ctx, s, 2, NULL, &v, &ev);
        ASSERT_TRUE(v == cases[i].want);
        toulmin_value_release(ev);
        toulmin_map_context_destroy(ctx);
    }
    free_specs(s, 2);
}

typedef struct { const char *name; toulmin_value *a, *b; double want; bool want_err; } pair_case;

static void run_pair_cases(toulmin_verdict_func fn, const char *a_name, const char *b_name, pair_case *cases,
                           size_t n) {
    toulmin_context *ctx = new_ctx();
    for (size_t i = 0; i < n; i++) {
        toulmin_spec *s[] = {in_val(a_name, cases[i].a), in_val(b_name, cases[i].b)};
        bool ok = rule_case(fn, ctx, s, 2, cases[i].want, cases[i].want_err);
        if (!ok) fprintf(stderr, "case %s failed\n", cases[i].name);
        ASSERT_TRUE(ok);
        free_specs(s, 2);
    }
    toulmin_map_context_destroy(ctx);
}

/* TestIsCurrentState_ValueTypes */
static void test_is_current_state_value_types(void) {
    pair_case cases[] = {
        {"int64 = string", toulmin_value_int(2), toulmin_value_string("2"), 1, false},
        {"int = json.Number", toulmin_value_int(2), toulmin_value_string("2"), 1, false},
        {"string = string", toulmin_value_string("pending"), toulmin_value_string("pending"), 1, false},
        {"int64 != other int", toulmin_value_int(2), toulmin_value_int(3), -1, false},
        {"empty both", toulmin_value_string(""), toulmin_value_string(""), -1, false},
        {"nil both", NULL, NULL, -1, false},
        {"bool from", toulmin_value_bool(false), toulmin_value_string("false"), -1, true},
        {"bool current-state", toulmin_value_string("true"), toulmin_value_bool(true), -1, true},
    };
    run_pair_cases(tangostd_state_is_current_state, "from", "current-state", cases, sizeof cases / sizeof cases[0]);
}

/* TestIsExpired_EmptySpecs */
static void test_is_expired_empty_specs(void) {
    toulmin_context *ctx = new_ctx();
    ASSERT_TRUE(rule_case(tangostd_state_is_expired, ctx, NULL, 0, -1, true));
    toulmin_map_context_destroy(ctx);
}

/* TestIsExpired */
static void test_is_expired(void) {
    int64_t now = tangostd__now();
    struct { int64_t exp; double want; } cases[] = {{now - HOUR_NS, 1}, {now + HOUR_NS, -1}};
    for (size_t i = 0; i < 2; i++) {
        tangostd_state_expiry_spec es;
        tangostd_state_expiry_spec_init(&es, cases[i].exp);
        toulmin_spec *s[] = {&es.base};
        toulmin_context *ctx = new_ctx();
        double v = 0;
        void *ev = NULL;
        tangostd_state_is_expired(ctx, s, 1, NULL, &v, &ev);
        ASSERT_TRUE(v == cases[i].want);
        toulmin_value_release(ev);
        toulmin_map_context_destroy(ctx);
    }
}

/* TestIsOwner_IDTypes */
static void test_is_owner_id_types(void) {
    pair_case cases[] = {
        {"int64 = int64", toulmin_value_int(5), toulmin_value_int(5), 1, false},
        {"int64 = string", toulmin_value_int(5), toulmin_value_string("5"), 1, false},
        {"string = int64", toulmin_value_string("5"), toulmin_value_int(5), 1, false},
        {"int64 = json.Number", toulmin_value_int(5), toulmin_value_string("5"), 1, false},
        {"json.Number = string", toulmin_value_string("5"), toulmin_value_string("5"), 1, false},
        {"int = int64", toulmin_value_int(5), toulmin_value_int(5), 1, false},
        {"int = string", toulmin_value_int(5), toulmin_value_string("5"), 1, false},
        {"int = json.Number", toulmin_value_int(5), toulmin_value_string("5"), 1, false},
        {"big int64 = string", toulmin_value_int(9007199254740993LL), toulmin_value_string("9007199254740993"), 1,
         false},
        {"big int64 != neighbour json.Number", toulmin_value_int(9007199254740993LL),
         toulmin_value_string("9007199254740992"), -1, false},
        {"int64 != other int64", toulmin_value_int(5), toulmin_value_int(6), -1, false},
        {"int64 != other string", toulmin_value_int(5), toulmin_value_string("6"), -1, false},
        {"int != other json.Number", toulmin_value_int(5), toulmin_value_string("6"), -1, false},
        {"leading zero is not 5", toulmin_value_int(5), toulmin_value_string("05"), -1, false},
        {"decimal text is not 5", toulmin_value_int(5), toulmin_value_string("5.0"), -1, false},
        {"exponent text is not 5", toulmin_value_int(5), toulmin_value_string("5e0"), -1, false},
        {"nil both", NULL, NULL, -1, false},
        {"empty both", toulmin_value_string(""), toulmin_value_string(""), -1, false},
        {"nil vs 0", NULL, toulmin_value_int(0), -1, false},
        {"bool id", toulmin_value_bool(true), toulmin_value_string("true"), -1, true},
        {"bool owner", toulmin_value_string("true"), toulmin_value_bool(true), -1, true},
    };
    run_pair_cases(tangostd_state_is_owner, "user-id", "resource-owner-id", cases, sizeof cases / sizeof cases[0]);
}

/* TestIsOwner_MissingKey */
static void test_is_owner_missing_key(void) {
    toulmin_context *ctx = new_ctx();
    toulmin_spec *s[] = {in_path("user-id", "userID"), in_path("resource-owner-id", "resourceOwnerID")};
    ASSERT_TRUE(rule_case(tangostd_state_is_owner, ctx, s, 2, -1, true));
    free_specs(s, 2);
    toulmin_map_context_destroy(ctx);
}

/* TestIsOwner */
static void test_is_owner(void) {
    tangostd_state_owner_spec os;
    tangostd_state_owner_spec_init(&os);
    toulmin_spec *u = in_path("user-id", "userID"), *o = in_path("resource-owner-id", "resourceOwnerID");
    toulmin_spec *s[] = {&os.base, u, o};
    struct { const char *uid, *oid; double want; } cases[] = {{"u1", "u1", 1}, {"u1", "u2", -1}};
    for (size_t i = 0; i < 2; i++) {
        toulmin_context *ctx = new_ctx();
        ctx->set(ctx, "userID", toulmin_value_string(cases[i].uid));
        ctx->set(ctx, "resourceOwnerID", toulmin_value_string(cases[i].oid));
        double v = 0;
        void *ev = NULL;
        tangostd_state_is_owner(ctx, s, 3, NULL, &v, &ev);
        ASSERT_TRUE(v == cases[i].want);
        toulmin_value_release(ev);
        toulmin_map_context_destroy(ctx);
    }
    toulmin_spec_free(u);
    toulmin_spec_free(o);
}

/* TestMachineAdd */
static void test_machine_add(void) {
    tangostd_state_machine *m = tangostd_state_new_machine();
    toulmin_graph *g = new_graph("test:add");
    ASSERT_TRUE(tangostd_state_machine_add(m, "pending", "accept", "accepted", g) == TOULMIN_OK);
    ASSERT_TRUE(m->n_transitions == 1);
    tangostd__state_transition *tr = m->n_transitions ? &m->transitions[0] : NULL;
    ASSERT_TRUE(tr && strcmp(tr->key, "pending:accept") == 0);
    ASSERT_TRUE(tr && strcmp(tr->from, "pending") == 0 && strcmp(tr->event, "accept") == 0 &&
                strcmp(tr->to, "accepted") == 0 && tr->graph == g);
    ASSERT_TRUE(m->n_order == 1 && strcmp(m->transitions[m->order[0]].key, "pending:accept") == 0);

    toulmin_graph *g2 = new_graph("test:add2");
    tangostd_state_machine_add(m, "pending", "reject", "rejected", g2);
    ASSERT_TRUE(m->n_order == 2 && strcmp(m->transitions[m->order[1]].key, "pending:reject") == 0);
    tangostd_state_machine_free(m);
    toulmin_graph_destroy(g);
    toulmin_graph_destroy(g2);
}

static const tangostd_state_transition_request accept_req = {"pending", "accepted", "accept"};

/* TestMachine_Can_Allowed */
static void test_machine_can_allowed(void) {
    tangostd_state_machine *m = tangostd_state_new_machine();
    toulmin_graph *g = new_graph("proposal:accept");
    toulmin_spec *s[2];
    add_current_state_rule(g, s);
    tangostd_state_machine_add(m, "pending", "accept", "accepted", g);
    tangostd_state_transition_context tc = {.current_state = "pending"};
    double verdict = 0;
    toulmin_error *err = tangostd_state_machine_can(m, &accept_req, &tc, &verdict);
    ASSERT_NULL(err);
    ASSERT_TRUE(verdict > 0);
    toulmin_error_free(err);
    tangostd_state_machine_free(m);
    toulmin_graph_destroy(g);
    free_specs(s, 2);
}

static toulmin_graph *cycle_graph(void) {
    toulmin_graph *g = new_graph("proposal:accept");
    toulmin_rule *a = toulmin_graph_rule_verdict(g, cycle_a, NULL);
    toulmin_rule *b = toulmin_graph_counter_verdict(g, cycle_b, NULL);
    toulmin_rule_attacks(b, a);
    toulmin_rule_attacks(a, b);
    return g;
}

/* TestMachine_Can_CycleError */
static void test_machine_can_cycle_error(void) {
    tangostd_state_machine *m = tangostd_state_new_machine();
    toulmin_graph *g = cycle_graph();
    tangostd_state_machine_add(m, "pending", "accept", "accepted", g);
    tangostd_state_transition_context tc = {.current_state = "pending"};
    double verdict = 0;
    toulmin_error *err = tangostd_state_machine_can(m, &accept_req, &tc, &verdict);
    ASSERT_NOT_NULL(err);
    ASSERT_TRUE(verdict == -1);
    toulmin_error_free(err);
    tangostd_state_machine_free(m);
    toulmin_graph_destroy(g);
}

/* TestMachine_Can_EmptyGraph */
static void test_machine_can_empty_graph(void) {
    tangostd_state_machine *m = tangostd_state_new_machine();
    toulmin_graph *g = new_graph("proposal:accept");
    tangostd_state_machine_add(m, "pending", "accept", "accepted", g);
    tangostd_state_transition_context tc = {.current_state = "pending"};
    double verdict = 0;
    toulmin_error *err = tangostd_state_machine_can(m, &accept_req, &tc, &verdict);
    ASSERT_NULL(err);
    ASSERT_TRUE(verdict == -1);
    toulmin_error_free(err);
    tangostd_state_machine_free(m);
    toulmin_graph_destroy(g);
}

/* TestMachine_Can_ExpiredWithOverride */
static void test_machine_can_expired_with_override(void) {
    tangostd_state_machine *m = tangostd_state_new_machine();
    int64_t expires_at = tangostd__now() - HOUR_NS;
    toulmin_graph *g = new_graph("proposal:accept");
    toulmin_spec *s[2];
    s[0] = in_path("from", "from");
    s[1] = in_path("current-state", "currentState");
    toulmin_rule *current = toulmin_graph_rule_verdict(g, tangostd_state_is_current_state, NULL);
    toulmin_rule_with(toulmin_rule_with(current, s[0]), s[1]);
    tangostd_state_expiry_spec es;
    tangostd_state_expiry_spec_init(&es, expires_at);
    toulmin_rule *expired = toulmin_rule_with(toulmin_graph_counter_verdict(g, tangostd_state_is_expired, NULL),
                                              &es.base);
    toulmin_rule *override = toulmin_graph_except_verdict(g, is_admin, NULL);
    toulmin_rule_attacks(expired, current);
    toulmin_rule_attacks(override, expired);
    tangostd_state_machine_add(m, "pending", "accept", "accepted", g);

    toulmin_value *res = toulmin_value_map();
    toulmin_value_map_set(res, "ExpiresAt", toulmin_value_time(expires_at));
    tangostd_state_transition_context tc = {.current_state = "pending", .resource = res};
    double verdict = 0;
    toulmin_error *err = tangostd_state_machine_can(m, &accept_req, &tc, &verdict);
    ASSERT_NULL(err);
    ASSERT_TRUE(verdict > 0);
    toulmin_error_free(err);
    toulmin_value_release(res);
    tangostd_state_machine_free(m);
    toulmin_graph_destroy(g);
    free_specs(s, 2);
}

/* TestMachine_Can_StateMismatch */
static void test_machine_can_state_mismatch(void) {
    tangostd_state_machine *m = tangostd_state_new_machine();
    toulmin_graph *g = new_graph("proposal:accept");
    toulmin_spec *s[2];
    add_current_state_rule(g, s);
    tangostd_state_machine_add(m, "pending", "accept", "accepted", g);
    tangostd_state_transition_context tc = {.current_state = "accepted"};
    double verdict = 0;
    toulmin_error *err = tangostd_state_machine_can(m, &accept_req, &tc, &verdict);
    ASSERT_NULL(err);
    ASSERT_TRUE(verdict <= 0);
    toulmin_error_free(err);
    tangostd_state_machine_free(m);
    toulmin_graph_destroy(g);
    free_specs(s, 2);
}

/* TestMachine_CanTrace_CycleError */
static void test_machine_can_trace_cycle_error(void) {
    tangostd_state_machine *m = tangostd_state_new_machine();
    toulmin_graph *g = cycle_graph();
    tangostd_state_machine_add(m, "pending", "accept", "accepted", g);
    tangostd_state_transition_context tc = {.current_state = "pending"};
    tangostd_state_trace_result *r = (tangostd_state_trace_result *)1;
    toulmin_error *err = tangostd_state_machine_can_trace(m, &accept_req, &tc, &r);
    ASSERT_NOT_NULL(err);
    ASSERT_NULL(r);
    toulmin_error_free(err);
    tangostd_state_machine_free(m);
    toulmin_graph_destroy(g);
}

/* TestMachine_CanTrace_EmptyGraph */
static void test_machine_can_trace_empty_graph(void) {
    tangostd_state_machine *m = tangostd_state_new_machine();
    toulmin_graph *g = new_graph("proposal:accept");
    tangostd_state_machine_add(m, "pending", "accept", "accepted", g);
    tangostd_state_transition_context tc = {.current_state = "pending"};
    tangostd_state_trace_result *r = NULL;
    toulmin_error *err = tangostd_state_machine_can_trace(m, &accept_req, &tc, &r);
    ASSERT_NULL(err);
    ASSERT_NOT_NULL(r);
    if (r) {
        ASSERT_TRUE(r->verdict == -1);
        ASSERT_STR_EQ(r->from, "pending");
        ASSERT_STR_EQ(r->to, "accepted");
        ASSERT_STR_EQ(r->event, "accept");
        ASSERT_TRUE(r->n_trace == 0);
    }
    tangostd_state_trace_result_free(r);
    toulmin_error_free(err);
    tangostd_state_machine_free(m);
    toulmin_graph_destroy(g);
}

/* TestMachine_CanTrace */
static void test_machine_can_trace(void) {
    tangostd_state_machine *m = tangostd_state_new_machine();
    toulmin_graph *g = new_graph("proposal:accept");
    toulmin_spec *s[2];
    add_current_state_rule(g, s);
    toulmin_graph_rule_verdict(g, is_auth, NULL);
    tangostd_state_machine_add(m, "pending", "accept", "accepted", g);
    tangostd_state_transition_context tc = {.current_state = "pending"};
    tangostd_state_trace_result *r = NULL;
    toulmin_error *err = tangostd_state_machine_can_trace(m, &accept_req, &tc, &r);
    ASSERT_NULL(err);
    ASSERT_NOT_NULL(r);
    if (r) {
        ASSERT_TRUE(r->verdict > 0);
        ASSERT_STR_EQ(r->from, "pending");
        ASSERT_STR_EQ(r->to, "accepted");
        ASSERT_STR_EQ(r->event, "accept");
        ASSERT_TRUE(r->n_trace > 0);
    }
    tangostd_state_trace_result_free(r);
    toulmin_error_free(err);
    tangostd_state_machine_free(m);
    toulmin_graph_destroy(g);
    free_specs(s, 2);
}

/* TestMachine_CanTrace_Unregistered */
static void test_machine_can_trace_unregistered(void) {
    tangostd_state_machine *m = tangostd_state_new_machine();
    tangostd_state_transition_context tc = {.current_state = "pending"};
    tangostd_state_trace_result *r = (tangostd_state_trace_result *)1;
    toulmin_error *err = tangostd_state_machine_can_trace(m, &accept_req, &tc, &r);
    ASSERT_NOT_NULL(err);
    ASSERT_STR_EQ(toulmin_error_message(err), "no transition registered for pending:accept");
    ASSERT_NULL(r);
    toulmin_error_free(err);
    tangostd_state_machine_free(m);
}

/* TestMachine_Can_UnregisteredTransition */
static void test_machine_can_unregistered_transition(void) {
    tangostd_state_machine *m = tangostd_state_new_machine();
    tangostd_state_transition_context tc = {.current_state = "pending"};
    double verdict = 0;
    toulmin_error *err = tangostd_state_machine_can(m, &accept_req, &tc, &verdict);
    ASSERT_NOT_NULL(err);
    toulmin_error_free(err);
    tangostd_state_machine_free(m);
}

/* TestNewMachine */
static void test_new_machine(void) {
    tangostd_state_machine *m = tangostd_state_new_machine();
    ASSERT_NOT_NULL(m);
    ASSERT_TRUE(m && m->n_transitions == 0);
    tangostd_state_machine_free(m);
}

void run_tests(void) {
    test_funcs();
    test_mermaid();
    test_mermaid_empty();
    test_is_current_state_rule();
    test_is_expired_rule();
    test_is_owner_rule();
    test_scalar_arg();
    test_scalar_form();
    test_build_state_context();
    test_spec_name_validate();
    test_is_current_state_missing_key();
    test_is_current_state();
    test_is_current_state_value_types();
    test_is_expired_empty_specs();
    test_is_expired();
    test_is_owner_id_types();
    test_is_owner_missing_key();
    test_is_owner();
    test_machine_add();
    test_machine_can_allowed();
    test_machine_can_cycle_error();
    test_machine_can_empty_graph();
    test_machine_can_expired_with_override();
    test_machine_can_state_mismatch();
    test_machine_can_trace_cycle_error();
    test_machine_can_trace_empty_graph();
    test_machine_can_trace();
    test_machine_can_trace_unregistered();
    test_machine_can_unregistered_transition();
    test_new_machine();
}
