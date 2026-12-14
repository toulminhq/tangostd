use std::any::Any;
use std::collections::HashMap;
use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, Graph, MapContext, Spec};

use super::build_approve_context::build_approve_context;
use super::num_arg::num_arg;
use super::*;
use crate::internal::testutil::{at, ctx_of, lit, lit_rc};
use crate::internal::{nil, AnyMap};

type RuleFn =
    fn(&dyn Context, &[Rc<dyn Spec>]) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>;

/// mock_org_tree_test.go: requester → manager.
struct MockOrgTree {
    managers: HashMap<String, String>,
}

impl OrgTree for MockOrgTree {
    // mock_org_tree_is_direct_manager_test.go
    fn is_direct_manager(&self, approver_id: &str, requester_id: &str) -> bool {
        self.managers
            .get(requester_id)
            .map(String::as_str)
            .unwrap_or("")
            == approver_id
    }

    // mock_org_tree_level_test.go
    fn level(&self, _user_id: &str) -> i64 {
        0
    }
}

fn org(pairs: &[(&str, &str)]) -> Rc<dyn OrgTree> {
    Rc::new(MockOrgTree {
        managers: pairs
            .iter()
            .map(|(k, v)| (k.to_string(), v.to_string()))
            .collect(),
    })
}

/// test_approver_test.go
#[derive(Debug, Clone, Default)]
#[allow(dead_code)]
struct TestApprover {
    id: String,
    role: String,
    level: i64,
}

fn s(v: &str) -> String {
    v.to_string()
}

fn is_err(ev: &Option<Rc<dyn Any>>) -> bool {
    ev.as_ref()
        .is_some_and(|e| e.downcast_ref::<Box<dyn Error>>().is_some())
}

fn spec<S: Spec>(sp: S) -> Rc<dyn Spec> {
    Rc::new(sp)
}

fn rc<T: Any>(v: T) -> Rc<dyn Any> {
    Rc::new(v)
}

/// `(이름, specs, want, want_err)` 표를 규칙에 돌린다.
fn run_cases(rule: RuleFn, ctx: &dyn Context, cases: Vec<(&str, Vec<Rc<dyn Spec>>, f64, bool)>) {
    for (name, specs, want, want_err) in cases {
        let (got, ev) = rule(ctx, &specs).unwrap();
        assert!(
            got == want && is_err(&ev) == want_err,
            "{name}: got {got}, err {}; want {want} (wantErr {want_err})",
            is_err(&ev)
        );
    }
}

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/approve"))
        .unwrap();
}

// approver_spec_name_test.go
#[test]
fn test_approver_spec_spec_name() {
    for sp in [
        ApproverSpec::default(),
        ApproverSpec {
            role: s("manager"),
            level: 3,
        },
    ] {
        assert_eq!(sp.spec_name(), "ApproverSpec");
    }
}

// approver_spec_validate_test.go
#[test]
fn test_approver_spec_validate() {
    for sp in [
        ApproverSpec::default(),
        ApproverSpec {
            role: s("manager"),
            level: 3,
        },
    ] {
        assert!(sp.validate().is_ok());
    }
}

// build_approve_context_test.go (equal_any_test.go·maps_equal_test.go는 형별 비교로 대신한다)
#[test]
fn test_build_approve_context() {
    let req = ApprovalRequest {
        amount: 1234.5,
        category: s("travel"),
        requester_id: s("u1"),
        description: s("flight tickets"),
        metadata: AnyMap::from([(s("trip"), rc(s("seoul")))]),
    };
    let tree = org(&[("u1", "m1")]);
    let ac = ApprovalContext {
        approver: rc(s("some-approver")),
        approver_id: s("m1"),
        approver_role: s("manager"),
        approver_level: 2,
        budget: Some(Budget {
            remaining: 500.0,
            frozen: false,
        }),
        org_tree: Some(tree.clone()),
        metadata: AnyMap::from([(s("region"), rc(s("kr")))]),
    };
    let ctx = build_approve_context(&req, &ac);
    let get = |k: &str| {
        ctx.get(k)
            .unwrap_or_else(|| panic!("Get({k:?}): not found"))
    };
    let str_of = |k: &str| get(k).downcast_ref::<String>().cloned().unwrap();
    assert_eq!(*get("amount").downcast_ref::<f64>().unwrap(), 1234.5);
    assert_eq!(str_of("category"), "travel");
    assert_eq!(str_of("requesterID"), "u1");
    assert_eq!(str_of("description"), "flight tickets");
    let rm = get("requestMetadata");
    let rm = rm.downcast_ref::<AnyMap>().unwrap();
    assert_eq!(rm.len(), 1);
    assert_eq!(rm["trip"].downcast_ref::<String>().unwrap(), "seoul");
    assert!(Rc::ptr_eq(&get("approver"), &ac.approver));
    assert_eq!(str_of("approverID"), "m1");
    assert_eq!(str_of("approverRole"), "manager");
    assert_eq!(*get("approverLevel").downcast_ref::<i64>().unwrap(), 2);
    assert_eq!(get("budget").downcast_ref::<Budget>(), ac.budget.as_ref());
    let got_tree = get("orgTree");
    let got_tree = got_tree.downcast_ref::<Rc<dyn OrgTree>>().unwrap();
    assert!(Rc::ptr_eq(got_tree, &tree));
    let md = get("metadata");
    let md = md.downcast_ref::<AnyMap>().unwrap();
    assert_eq!(md.len(), 1);
    assert_eq!(md["region"].downcast_ref::<String>().unwrap(), "kr");

    // None budget·orgTree는 nil이다(Go nil 포인터·인터페이스).
    let ctx = build_approve_context(&req, &ApprovalContext::default());
    assert!(ctx.get("budget").unwrap().is::<()>());
    assert!(ctx.get("orgTree").unwrap().is::<()>());
    assert!(ctx.get("approver").unwrap().is::<()>());
}

fn always_one(
    _: &dyn Context,
    _: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    Ok((1.0, None))
}

fn steps_results(f: &Flow, i: usize) -> usize {
    let ctx: Rc<dyn Context> = Rc::new(MapContext::new());
    f.steps[i].graph.evaluate(&ctx, None).unwrap().len()
}

// flow_add_step_test.go: Go는 그래프 포인터를 비교한다. Rust `Graph`는 같음을 드러내지
// 않으므로, 덧붙인 뒤 원래 그래프에 규칙을 더해 단계 그래프가 같은 그래프인지 본다.
#[test]
fn test_flow_add_step() {
    let mut f = new_flow("expense");
    let g1 = Graph::new("step1");
    let g2 = Graph::new("step2");
    let got: *const Flow = f.add_step("manager", g1.clone());
    assert!(std::ptr::eq(got, &f), "AddStep must return the receiver");
    assert_eq!(f.steps.len(), 1);
    assert_eq!(f.steps[0].name, "manager");
    f.add_step("finance", g2.clone())
        .add_step("ceo", g1.clone());
    assert_eq!(f.steps.len(), 3);
    assert_eq!(f.steps[1].name, "finance");
    assert_eq!(f.steps[2].name, "ceo");
    g1.rule(always_one).unwrap();
    assert_eq!(steps_results(&f, 0), 1, "steps[0] graph is g1");
    assert_eq!(steps_results(&f, 1), 0, "steps[1] graph is g2");
    assert_eq!(steps_results(&f, 2), 1, "steps[2] graph is g1");
}

fn cycle_a(
    _: &dyn Context,
    _: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    Ok((1.0, None))
}

fn cycle_b(
    _: &dyn Context,
    _: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    Ok((1.0, None))
}

// flow_evaluate_test.go
#[test]
fn test_flow_evaluate() {
    // step graph evaluation error is propagated
    let g = Graph::new("expense:cyclic");
    let a = g.rule(cycle_a).unwrap();
    let b = g.counter(cycle_b).unwrap();
    b.attacks(&a).unwrap();
    a.attacks(&b).unwrap();
    let mut f = new_flow("expense");
    f.add_step("manager", g);
    let req = ApprovalRequest {
        amount: 100.0,
        ..Default::default()
    };
    assert!(
        f.evaluate(&req, &|_| ApprovalContext::default()).is_err(),
        "expected a cycle error"
    );

    // no results defaults verdict to -1 and rejects
    let mut f = new_flow("expense");
    f.add_step("manager", Graph::new("expense:empty"));
    let result = f.evaluate(&req, &|_| ApprovalContext::default()).unwrap();
    assert!(!result.approved);
    assert_eq!(result.steps.len(), 1);
    assert_eq!(result.steps[0].verdict, -1.0);
}

// new_flow_test.go
#[test]
fn test_new_flow() {
    let f = new_flow("expense");
    assert_eq!(f.name, "expense");
    assert!(f.steps.is_empty());
}

// non_finite_test.go
#[test]
fn test_non_finite() {
    let ctx = MapContext::new();
    let budget = Budget {
        remaining: 1000.0,
        frozen: false,
    };
    let cases: Vec<(&str, RuleFn, Vec<Rc<dyn Spec>>, f64)> = vec![
        (
            "IsSmallAmount NaN",
            is_small_amount,
            vec![lit("amount", f64::NAN), lit("max", 100.0)],
            -1.0,
        ),
        (
            "IsSmallAmount -Inf",
            is_small_amount,
            vec![lit("amount", f64::NEG_INFINITY), lit("max", 100.0)],
            -1.0,
        ),
        (
            "IsSmallAmount ok",
            is_small_amount,
            vec![lit("amount", 50.0), lit("max", 100.0)],
            1.0,
        ),
        (
            "IsUnderBudget NaN",
            is_under_budget,
            vec![lit("amount", f64::NAN), lit("budget", budget.clone())],
            -1.0,
        ),
        (
            "IsUnderBudget ok",
            is_under_budget,
            vec![lit("amount", 10.0), lit("budget", budget.clone())],
            1.0,
        ),
        (
            "IsAboveLevel +Inf",
            is_above_level,
            vec![lit("approver-level", f64::INFINITY), lit("level", 3i64)],
            -1.0,
        ),
        (
            "HasApprovalRole empty vs empty",
            has_approval_role,
            vec![lit("approver-role", s("")), lit("role", s(""))],
            -1.0,
        ),
        (
            "HasApprovalRole same",
            has_approval_role,
            vec![lit("approver-role", s("cfo")), lit("role", s("cfo"))],
            1.0,
        ),
    ];
    for (name, rule, specs, want) in cases {
        let (v, _) = rule(&ctx, &specs).unwrap();
        assert_eq!(v, want, "{name}");
    }
}

// num_arg_test.go: Go `int`는 `isize`다.
#[test]
fn test_num_arg() {
    let cases: Vec<(&str, Vec<Rc<dyn Spec>>, f64, bool)> = vec![
        ("missing", vec![], 0.0, true),
        ("float64", vec![lit("n", 1.5)], 1.5, false),
        ("int64", vec![lit("n", 7i64)], 7.0, false),
        ("int", vec![lit("n", 3isize)], 3.0, false),
        ("nil", vec![lit_rc("n", nil())], 0.0, true),
        ("string", vec![lit("n", s("5"))], 0.0, true),
        ("NaN", vec![lit("n", f64::NAN)], 0.0, true),
        ("+Inf", vec![lit("n", f64::INFINITY)], 0.0, true),
    ];
    for (name, specs, want, want_err) in cases {
        let r = num_arg(&MapContext::new(), &specs, "n");
        assert_eq!(r.is_err(), want_err, "{name}: {r:?}");
        assert_eq!(r.unwrap_or(0.0), want, "{name}");
    }
    let e = num_arg(&MapContext::new(), &[lit("n", s("5"))], "n").unwrap_err();
    assert_eq!(
        e.to_string(),
        "approve: input \"n\": want a number, got string"
    );
    let e = num_arg(&MapContext::new(), &[lit("n", f64::INFINITY)], "n").unwrap_err();
    assert_eq!(
        e.to_string(),
        "approve: input \"n\": +Inf is not a finite number"
    );
}

// rule_has_approval_role_test.go
#[test]
fn test_has_approval_role_inputs() {
    let have = || lit("approver-role", s("finance"));
    let ap = |r: &str| {
        spec(ApproverSpec {
            role: s(r),
            level: 0,
        })
    };
    let ctx = ctx_of(vec![("approverRole", rc(s("manager")))]);
    run_cases(
        has_approval_role,
        &ctx,
        vec![
            ("missing approver-role", vec![ap("finance")], -1.0, true),
            ("spec match", vec![have(), ap("finance")], 1.0, false),
            ("spec mismatch", vec![have(), ap("manager")], -1.0, false),
            (
                "role input match",
                vec![have(), lit("role", s("finance"))],
                1.0,
                false,
            ),
            (
                "role input mismatch",
                vec![have(), lit("role", s("ceo"))],
                -1.0,
                false,
            ),
            ("role input missing", vec![have()], -1.0, true),
            (
                "approver-role from ctx path",
                vec![at("approver-role", &["approverRole"]), ap("manager")],
                1.0,
                false,
            ),
        ],
    );
}

// rule_is_above_level_test.go: ctx 경로의 Go `int`는 `isize`다.
#[test]
fn test_is_above_level_inputs() {
    let lv = || lit("approver-level", 3i64);
    let ap = |l: i64| {
        spec(ApproverSpec {
            role: s(""),
            level: l,
        })
    };
    let ctx = ctx_of(vec![("approverLevel", rc(5isize))]);
    run_cases(
        is_above_level,
        &ctx,
        vec![
            ("missing approver-level", vec![ap(1)], -1.0, true),
            (
                "non-numeric approver-level",
                vec![lit("approver-level", s("high")), ap(1)],
                -1.0,
                true,
            ),
            ("spec above", vec![lv(), ap(2)], 1.0, false),
            ("spec equal", vec![lv(), ap(3)], 1.0, false),
            ("spec below", vec![lv(), ap(4)], -1.0, false),
            (
                "level input above",
                vec![lv(), lit("level", 2i64)],
                1.0,
                false,
            ),
            (
                "level input below",
                vec![lv(), lit("level", 5i64)],
                -1.0,
                false,
            ),
            ("level input missing", vec![lv()], -1.0, true),
            (
                "approver-level int from ctx path",
                vec![at("approver-level", &["approverLevel"]), lit("level", 5i64)],
                1.0,
                false,
            ),
        ],
    );
}

fn budget(remaining: f64, frozen: bool) -> Budget {
    Budget { remaining, frozen }
}

// rule_is_budget_frozen_test.go
#[test]
fn test_is_budget_frozen_inputs() {
    let ctx = ctx_of(vec![("budget", rc(budget(0.0, true)))]);
    run_cases(
        is_budget_frozen,
        &ctx,
        vec![
            ("frozen", vec![lit("budget", budget(0.0, true))], 1.0, false),
            (
                "not frozen",
                vec![lit("budget", Budget::default())],
                -1.0,
                false,
            ),
            (
                "frozen from ctx path",
                vec![at("budget", &["budget"])],
                1.0,
                false,
            ),
            ("missing", vec![], -1.0, true),
            (
                "wrong type",
                vec![lit("budget", s("not-a-budget"))],
                -1.0,
                true,
            ),
            ("nil budget", vec![lit_rc("budget", nil())], -1.0, true),
        ],
    );
}

// rule_is_ceo_override_test.go
#[test]
fn test_is_ceo_override_inputs() {
    let ctx = ctx_of(vec![("approverRole", rc(s("ceo")))]);
    run_cases(
        is_ceo_override,
        &ctx,
        vec![
            (
                "ceo from ctx path",
                vec![at("approver-role", &["approverRole"])],
                1.0,
                false,
            ),
            (
                "not ceo",
                vec![lit("approver-role", s("manager"))],
                -1.0,
                false,
            ),
            ("missing", vec![], -1.0, true),
            ("wrong type", vec![lit("approver-role", 42i64)], -1.0, true),
        ],
    );
}

// rule_is_direct_manager_test.go
#[test]
fn test_is_direct_manager_inputs() {
    let o = org(&[("emp-1", "mgr-1")]);
    let tree = || lit("org-tree", o.clone());
    let approver = || lit("approver-id", s("mgr-1"));
    let requester = || lit("requester-id", s("emp-1"));
    run_cases(
        is_direct_manager,
        &MapContext::new(),
        vec![
            (
                "direct manager",
                vec![tree(), approver(), requester()],
                1.0,
                false,
            ),
            (
                "not direct manager",
                vec![tree(), lit("approver-id", s("mgr-2")), requester()],
                -1.0,
                false,
            ),
            (
                "missing org-tree",
                vec![approver(), requester()],
                -1.0,
                true,
            ),
            (
                "wrong-type org-tree",
                vec![lit("org-tree", s("not-a-tree")), approver(), requester()],
                -1.0,
                true,
            ),
            (
                "nil org-tree",
                vec![lit_rc("org-tree", nil()), approver(), requester()],
                -1.0,
                true,
            ),
            ("missing approver-id", vec![tree(), requester()], -1.0, true),
            ("missing requester-id", vec![tree(), approver()], -1.0, true),
        ],
    );
}

// rule_is_small_amount_test.go
#[test]
fn test_is_small_amount_inputs() {
    let amount = || lit("amount", 10000i64);
    let th = |m: f64| spec(ThresholdSpec { max: m });
    let ctx = ctx_of(vec![("amount", rc(5000.0))]);
    run_cases(
        is_small_amount,
        &ctx,
        vec![
            ("missing amount", vec![th(10000.0)], -1.0, true),
            (
                "non-numeric amount",
                vec![lit("amount", s("5000")), th(10000.0)],
                -1.0,
                true,
            ),
            ("spec small", vec![amount(), th(20000.0)], 1.0, false),
            ("spec equal", vec![amount(), th(10000.0)], 1.0, false),
            ("spec large", vec![amount(), th(5000.0)], -1.0, false),
            (
                "max input small",
                vec![amount(), lit("max", 10000i64)],
                1.0,
                false,
            ),
            (
                "max input large",
                vec![amount(), lit("max", 9999i64)],
                -1.0,
                false,
            ),
            ("max input missing", vec![amount()], -1.0, true),
            (
                "amount float64 from ctx path",
                vec![at("amount", &["amount"]), th(10000.0)],
                1.0,
                false,
            ),
        ],
    );
}

// rule_is_under_budget_test.go
#[test]
fn test_is_under_budget_inputs() {
    let amount = || lit("amount", 10000i64);
    let b = |r: f64| lit("budget", budget(r, false));
    let ctx = ctx_of(vec![
        ("amount", rc(5000.0)),
        ("budget", rc(budget(10000.0, false))),
    ]);
    run_cases(
        is_under_budget,
        &ctx,
        vec![
            ("under", vec![amount(), b(20000.0)], 1.0, false),
            ("equal", vec![amount(), b(10000.0)], 1.0, false),
            ("over", vec![amount(), b(5000.0)], -1.0, false),
            (
                "from ctx paths",
                vec![at("amount", &["amount"]), at("budget", &["budget"])],
                1.0,
                false,
            ),
            ("missing amount", vec![b(20000.0)], -1.0, true),
            ("missing budget", vec![amount()], -1.0, true),
            (
                "wrong-type budget",
                vec![amount(), lit("budget", s("not-a-budget"))],
                -1.0,
                true,
            ),
            (
                "nil budget",
                vec![amount(), lit_rc("budget", nil())],
                -1.0,
                true,
            ),
        ],
    );
}

// rule_is_urgent_test.go: Go의 타입 있는 nil map은 빈 map이다.
#[test]
fn test_is_urgent_inputs() {
    let meta = |m: AnyMap| vec![lit("request-metadata", m)];
    let ctx = ctx_of(vec![(
        "requestMetadata",
        rc(AnyMap::from([(s("urgent"), rc(true))])),
    )]);
    run_cases(
        is_urgent,
        &ctx,
        vec![
            (
                "urgent from ctx path",
                vec![at("request-metadata", &["requestMetadata"])],
                1.0,
                false,
            ),
            ("no urgent key", meta(AnyMap::new()), -1.0, false),
            ("nil map", meta(AnyMap::new()), -1.0, false),
            (
                "non-bool urgent",
                meta(AnyMap::from([(s("urgent"), rc(s("yes")))])),
                -1.0,
                false,
            ),
            ("missing", vec![], -1.0, true),
            (
                "wrong type",
                vec![lit("request-metadata", s("not-a-map"))],
                -1.0,
                true,
            ),
        ],
    );
}

fn manager_graph(name: &str) -> Graph {
    let g = Graph::new(name);
    g.rule(is_direct_manager)
        .unwrap()
        .with_spec(p("org-tree", "orgTree"))
        .unwrap()
        .with_spec(p("approver-id", "approverID"))
        .unwrap()
        .with_spec(p("requester-id", "requesterID"))
        .unwrap();
    g
}

/// 경로 입력 `InSpec{Name, Path: [path]}`(`with_spec`용).
fn p(name: &str, path: &str) -> toulmin::InSpec {
    toulmin::InSpec {
        name: name.into(),
        path: vec![path.into()],
        ..Default::default()
    }
}

// test_flow_all_passed_test.go
#[test]
fn test_flow_all_passed() {
    let o = org(&[("emp-1", "mgr-1")]);
    let g = manager_graph("expense:manager");
    g.rule(is_under_budget)
        .unwrap()
        .with_spec(p("amount", "amount"))
        .unwrap()
        .with_spec(p("budget", "budget"))
        .unwrap();
    let mut f = new_flow("expense");
    f.add_step("manager", g);
    let req = ApprovalRequest {
        amount: 5000.0,
        requester_id: s("emp-1"),
        ..Default::default()
    };
    let result = f
        .evaluate(&req, &|_| ApprovalContext {
            approver: rc(TestApprover {
                id: s("mgr-1"),
                ..Default::default()
            }),
            approver_id: s("mgr-1"),
            budget: Some(budget(10000.0, false)),
            org_tree: Some(o.clone()),
            ..Default::default()
        })
        .unwrap();
    assert!(result.approved, "expected approved");
}

fn budget_frozen_graph(name: &str) -> (Graph, toulmin::Rule) {
    let g = Graph::new(name);
    let b = g
        .rule(is_under_budget)
        .unwrap()
        .with_spec(p("amount", "amount"))
        .unwrap()
        .with_spec(p("budget", "budget"))
        .unwrap();
    let frozen = g
        .counter(is_budget_frozen)
        .unwrap()
        .with_spec(p("budget", "budget"))
        .unwrap();
    frozen.attacks(&b).unwrap();
    (g, frozen)
}

// test_flow_ceo_override_test.go
#[test]
fn test_flow_ceo_override() {
    let (g, frozen) = budget_frozen_graph("expense:finance");
    let ceo = g
        .except(is_ceo_override)
        .unwrap()
        .with_spec(p("approver-role", "approverRole"))
        .unwrap();
    ceo.attacks(&frozen).unwrap();
    let mut f = new_flow("expense");
    f.add_step("finance", g);
    let req = ApprovalRequest {
        amount: 5000.0,
        ..Default::default()
    };
    let result = f
        .evaluate(&req, &|_| ApprovalContext {
            approver: rc(TestApprover {
                role: s("ceo"),
                ..Default::default()
            }),
            approver_role: s("ceo"),
            budget: Some(budget(10000.0, true)),
            ..Default::default()
        })
        .unwrap();
    assert!(
        result.approved,
        "expected approved (CEO override defeats frozen)"
    );
}

// test_flow_frozen_with_urgent_defeat_test.go
#[test]
fn test_flow_frozen_with_urgent_defeat() {
    let (g, frozen) = budget_frozen_graph("expense:manager");
    let urgent = g
        .except(is_urgent)
        .unwrap()
        .with_spec(p("request-metadata", "requestMetadata"))
        .unwrap();
    urgent.attacks(&frozen).unwrap();
    let mut f = new_flow("expense");
    f.add_step("manager", g);
    let req = ApprovalRequest {
        amount: 5000.0,
        metadata: AnyMap::from([(s("urgent"), rc(true))]),
        ..Default::default()
    };
    let result = f
        .evaluate(&req, &|_| ApprovalContext {
            budget: Some(budget(10000.0, true)),
            ..Default::default()
        })
        .unwrap();
    assert!(result.approved, "expected approved (urgent defeats frozen)");
}

// test_flow_multi_step_second_rejects_test.go
#[test]
fn test_flow_multi_step_second_rejects() {
    let o = org(&[("emp-1", "mgr-1")]);
    let g1 = manager_graph("expense:manager");
    let g2 = Graph::new("expense:finance");
    g2.rule(has_approval_role)
        .unwrap()
        .with_spec(p("approver-role", "approverRole"))
        .unwrap()
        .with_spec(ApproverSpec {
            role: s("finance"),
            level: 0,
        })
        .unwrap();
    let mut f = new_flow("expense");
    f.add_step("manager", g1).add_step("finance", g2);
    let req = ApprovalRequest {
        requester_id: s("emp-1"),
        ..Default::default()
    };
    let result = f
        .evaluate(&req, &|step| match step {
            "manager" => ApprovalContext {
                approver: rc(TestApprover {
                    id: s("mgr-1"),
                    ..Default::default()
                }),
                approver_id: s("mgr-1"),
                org_tree: Some(o.clone()),
                ..Default::default()
            },
            "finance" => ApprovalContext {
                approver: rc(TestApprover {
                    role: s("manager"),
                    ..Default::default()
                }),
                approver_role: s("manager"),
                ..Default::default()
            },
            _ => ApprovalContext::default(),
        })
        .unwrap();
    assert!(!result.approved, "expected rejected at finance step");
    assert_eq!(result.steps.len(), 2);
}

// test_flow_step_rejected_test.go
#[test]
fn test_flow_step_rejected() {
    let o = org(&[("emp-1", "mgr-1")]);
    let mut f = new_flow("expense");
    f.add_step("manager", manager_graph("expense:manager"));
    let req = ApprovalRequest {
        requester_id: s("emp-1"),
        ..Default::default()
    };
    let result = f
        .evaluate(&req, &|_| ApprovalContext {
            approver: rc(TestApprover {
                id: s("mgr-2"),
                ..Default::default()
            }),
            approver_id: s("mgr-2"),
            org_tree: Some(o.clone()),
            ..Default::default()
        })
        .unwrap();
    assert!(!result.approved, "expected rejected (not direct manager)");
}

// test_has_approval_role_test.go
#[test]
fn test_has_approval_role() {
    for (name, role, have, want) in [
        ("match", "finance", "finance", 1.0),
        ("mismatch", "finance", "manager", -1.0),
    ] {
        let ctx = ctx_of(vec![("approverRole", rc(s(have)))]);
        let specs = vec![
            at("approver-role", &["approverRole"]),
            spec(ApproverSpec {
                role: s(role),
                level: 0,
            }),
        ];
        let (got, _) = has_approval_role(&ctx, &specs).unwrap();
        assert_eq!(got, want, "{name}");
    }
}

// test_is_above_level_test.go
#[test]
fn test_is_above_level() {
    for (name, level, min, want) in [
        ("above", 5isize, 3, 1.0),
        ("equal", 3, 3, 1.0),
        ("below", 2, 3, -1.0),
    ] {
        let ctx = ctx_of(vec![("approverLevel", rc(level))]);
        let specs = vec![
            at("approver-level", &["approverLevel"]),
            spec(ApproverSpec {
                role: s(""),
                level: min,
            }),
        ];
        let (got, _) = is_above_level(&ctx, &specs).unwrap();
        assert_eq!(got, want, "{name}");
    }
}

// test_is_budget_frozen_test.go
#[test]
fn test_is_budget_frozen() {
    for (name, frozen, want) in [("frozen", true, 1.0), ("not frozen", false, -1.0)] {
        let ctx = ctx_of(vec![("budget", rc(budget(0.0, frozen)))]);
        let (got, _) = is_budget_frozen(&ctx, &[at("budget", &["budget"])]).unwrap();
        assert_eq!(got, want, "{name}");
    }
}

// test_is_ceo_override_test.go
#[test]
fn test_is_ceo_override() {
    for (name, role, want) in [("ceo", "ceo", 1.0), ("not ceo", "manager", -1.0)] {
        let ctx = ctx_of(vec![("approverRole", rc(s(role)))]);
        let (got, _) = is_ceo_override(&ctx, &[at("approver-role", &["approverRole"])]).unwrap();
        assert_eq!(got, want, "{name}");
    }
}

// test_is_direct_manager_test.go
#[test]
fn test_is_direct_manager() {
    let o = org(&[("emp-1", "mgr-1")]);
    let specs = vec![
        at("org-tree", &["orgTree"]),
        at("approver-id", &["approverID"]),
        at("requester-id", &["requesterID"]),
    ];
    for (name, id, want) in [("is manager", "mgr-1", 1.0), ("not manager", "mgr-2", -1.0)] {
        let approver = TestApprover {
            id: s(id),
            ..Default::default()
        };
        let ctx = ctx_of(vec![
            ("requesterID", rc(s("emp-1"))),
            ("approverID", rc(approver.id.clone())),
            ("orgTree", rc(o.clone())),
        ]);
        let (got, _) = is_direct_manager(&ctx, &specs).unwrap();
        assert_eq!(got, want, "{name}");
    }
}

// test_is_small_amount_test.go
#[test]
fn test_is_small_amount() {
    for (name, amount, threshold, want) in [
        ("small", 5000.0, 10000.0, 1.0),
        ("equal", 10000.0, 10000.0, 1.0),
        ("large", 15000.0, 10000.0, -1.0),
    ] {
        let ctx = ctx_of(vec![("amount", rc(amount))]);
        let specs = vec![
            at("amount", &["amount"]),
            spec(ThresholdSpec { max: threshold }),
        ];
        let (got, _) = is_small_amount(&ctx, &specs).unwrap();
        assert_eq!(got, want, "{name}");
    }
}

// test_is_under_budget_test.go
#[test]
fn test_is_under_budget() {
    let specs = vec![at("amount", &["amount"]), at("budget", &["budget"])];
    for (name, amount, remaining, want) in [
        ("under", 5000.0, 10000.0, 1.0),
        ("equal", 10000.0, 10000.0, 1.0),
        ("over", 15000.0, 10000.0, -1.0),
    ] {
        let ctx = ctx_of(vec![
            ("amount", rc(amount)),
            ("budget", rc(budget(remaining, false))),
        ]);
        let (got, _) = is_under_budget(&ctx, &specs).unwrap();
        assert_eq!(got, want, "{name}");
    }
}

// test_is_urgent_test.go
#[test]
fn test_is_urgent() {
    for (name, meta, want) in [
        ("urgent", AnyMap::from([(s("urgent"), rc(true))]), 1.0),
        ("not urgent", AnyMap::new(), -1.0),
        ("nil meta", AnyMap::new(), -1.0),
    ] {
        let ctx = ctx_of(vec![("requestMetadata", rc(meta))]);
        let (got, _) = is_urgent(&ctx, &[at("request-metadata", &["requestMetadata"])]).unwrap();
        assert_eq!(got, want, "{name}");
    }
}

// threshold_spec_name_test.go
#[test]
fn test_threshold_spec_spec_name() {
    for sp in [ThresholdSpec::default(), ThresholdSpec { max: 10000.0 }] {
        assert_eq!(sp.spec_name(), "ThresholdSpec");
    }
}

// threshold_spec_validate_test.go
#[test]
fn test_threshold_spec_validate() {
    for (name, max, want_err) in [
        ("negative max is invalid", -1.0, true),
        ("zero max is invalid", 0.0, true),
        ("positive max is valid", 10000.0, false),
    ] {
        assert_eq!(
            ThresholdSpec { max }.validate().is_err(),
            want_err,
            "{name}"
        );
    }
}

#[test]
fn disputed_second_warrant_rejects() {
    let g = Graph::new("two");
    g.rule(cycle_a).unwrap();
    let r = g.rule(cycle_b).unwrap();
    g.counter(|_: &dyn Context, _: &[Rc<dyn Spec>]| Ok((true, None)))
        .unwrap()
        .attacks(&r)
        .unwrap();
    let mut f = new_flow("test");
    f.add_step("review", g);
    let got = f
        .evaluate(&ApprovalRequest::default(), &|_| ApprovalContext::default())
        .unwrap();
    assert!(!got.approved);
    assert_eq!(got.steps[0].verdict, 0.0);
    assert!(got.steps[0].trace.len() >= 3);
}
