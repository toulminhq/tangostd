use std::any::Any;
use std::collections::HashMap;
use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, MapContext, Spec};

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
