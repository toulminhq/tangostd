use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, Graph, InSpec, MapContext, Spec};

use super::arg_num::arg_num;
use super::build_feature_context::build_feature_context;
use super::hash_percentage::hash_percentage;
use super::spec_of::spec_of;
use super::*;
use crate::internal::testutil::{ctx_of, lit, lit_rc};
use crate::internal::{nil, AnyList, AnyMap};

type RuleFn =
    fn(&dyn Context, &[Rc<dyn Spec>]) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>;

fn s(v: &str) -> String {
    v.to_string()
}

fn rc<T: Any>(v: T) -> Rc<dyn Any> {
    Rc::new(v)
}

fn spec<S: Spec>(sp: S) -> Rc<dyn Spec> {
    Rc::new(sp)
}

fn is_err(ev: &Option<Rc<dyn Any>>) -> bool {
    ev.as_ref()
        .is_some_and(|e| e.downcast_ref::<Box<dyn Error>>().is_some())
}

fn p(name: &str, path: &[&str]) -> InSpec {
    InSpec {
        name: name.into(),
        path: path.iter().map(|x| x.to_string()).collect(),
        ..Default::default()
    }
}

fn pin(name: &str, path: &[&str]) -> Rc<dyn Spec> {
    Rc::new(p(name, path))
}

fn attrs_of(items: Vec<(&str, Rc<dyn Any>)>) -> AnyMap {
    items.into_iter().map(|(k, v)| (s(k), v)).collect()
}

fn attr_spec(key: &str, value: Rc<dyn Any>) -> Rc<dyn Spec> {
    spec(AttributeSpec { key: s(key), value })
}

fn region(r: &str) -> Rc<dyn Spec> {
    spec(RegionSpec { region: s(r) })
}

fn pct(v: f64) -> Rc<dyn Spec> {
    spec(PercentageSpec { percentage: v })
}

/// 규칙을 부르고 `(verdict, 증거가 오류인가, 증거가 있는가)`를 낸다.
fn call(rule: RuleFn, ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> (f64, bool, bool) {
    let (v, ev) = rule(ctx, specs).unwrap();
    (v, is_err(&ev), ev.is_some())
}

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/feature"))
        .unwrap();
}

// arg_num_test.go
#[test]
fn test_arg_num() {
    let ctx = MapContext::new();
    let r#in = |v: Rc<dyn Any>| vec![lit_rc("n", v)];
    assert_eq!(arg_num(&ctx, &r#in(rc(0.25)), "n").unwrap(), 0.25);
    assert_eq!(arg_num(&ctx, &r#in(rc(3i64)), "n").unwrap(), 3.0);
    assert_eq!(arg_num(&ctx, &r#in(rc(7isize)), "n").unwrap(), 7.0);
    assert!(arg_num(&ctx, &r#in(rc(s("x"))), "n").is_err());
    assert!(arg_num(&ctx, &r#in(rc(f64::NAN)), "n").is_err());
    assert!(arg_num(&ctx, &r#in(rc(f64::NEG_INFINITY)), "n").is_err());
    let e = arg_num(&ctx, &[], "n").unwrap_err();
    assert_eq!(e.to_string(), "feature: missing input \"n\"");
}

// non_finite_test.go
#[test]
fn test_non_finite() {
    let ctx = MapContext::new();
    let id = || lit("user-id", s("u1"));
    let (v, err, _) = call(
        is_user_in_percentage,
        &ctx,
        &[id(), lit("percentage", f64::INFINITY)],
    );
    assert!(v == -1.0 && err, "+Inf percentage");
    assert_eq!(
        call(is_user_in_percentage, &ctx, &[id(), lit("percentage", 1.0)]).0,
        1.0,
        "100% rollout"
    );
}

// rule_has_attribute_test.go
#[test]
fn test_has_attribute_rule() {
    let ctx = MapContext::new();
    let attrs = || lit("attributes", attrs_of(vec![("plan", rc(s("pro")))]));
    let key = |k: &str| lit("key", s(k));
    let value = || lit("value", s("pro"));
    let cases: Vec<(&str, Vec<Rc<dyn Spec>>, f64, bool)> = vec![
        (
            "spec match",
            vec![attrs(), attr_spec("plan", rc(s("pro")))],
            1.0,
            false,
        ),
        (
            "spec mismatch",
            vec![attr_spec("plan", rc(s("free"))), attrs()],
            -1.0,
            false,
        ),
        (
            "input match",
            vec![attrs(), key("plan"), value()],
            1.0,
            false,
        ),
        (
            "missing key",
            vec![attrs(), key("tier"), value()],
            -1.0,
            false,
        ),
        ("no key", vec![attrs(), value()], -1.0, true),
        ("no value", vec![attrs(), key("plan")], -1.0, true),
        (
            "non-map attributes",
            vec![
                lit("attributes", s("not-a-map")),
                attr_spec("plan", rc(s("pro"))),
            ],
            -1.0,
            true,
        ),
    ];
    for (name, specs, want, want_err) in cases {
        let (v, err, some) = call(has_attribute, &ctx, &specs);
        assert!(
            v == want && err == want_err && some == want_err,
            "{name}: {v}"
        );
    }
    let (_, ev) = has_attribute(&ctx, &[attrs(), key("plan")]).unwrap();
    let e = ev.unwrap();
    assert_eq!(
        e.downcast_ref::<Box<dyn Error>>().unwrap().to_string(),
        "feature: missing input \"value\""
    );
}

/// optional bool 규칙(rule_is_beta_user_test.go 등).
fn check_opt_bool_rule(rule: RuleFn, name: &str) {
    let ctx = MapContext::new();
    assert_eq!(
        call(rule, &ctx, &[lit(name, true)]),
        (1.0, false, false),
        "{name} true"
    );
    assert_eq!(
        call(rule, &ctx, &[lit(name, false)]),
        (-1.0, false, false),
        "{name} false"
    );
    assert_eq!(
        call(rule, &ctx, &[]),
        (-1.0, false, false),
        "{name} missing"
    );
    assert_eq!(
        call(rule, &ctx, &[lit(name, s("yes"))]),
        (-1.0, true, true),
        "{name} non-bool"
    );
}

// rule_is_beta_user_test.go
#[test]
fn test_is_beta_user_rule() {
    check_opt_bool_rule(is_beta_user, "beta");
}

// rule_is_internal_staff_test.go
#[test]
fn test_is_internal_staff_rule() {
    check_opt_bool_rule(is_internal_staff, "internal");
}

// rule_is_legacy_browser_test.go
#[test]
fn test_is_legacy_browser_rule() {
    check_opt_bool_rule(is_legacy_browser, "legacy-browser");
}

// rule_is_region_test.go: Go `int`는 `isize`다.
#[test]
fn test_is_region_rule() {
    let ctx = MapContext::new();
    let user = |v: Rc<dyn Any>| lit_rc("user-region", v);
    let reg = |v: &str| lit("region", s(v));
    let cases: Vec<(&str, Vec<Rc<dyn Spec>>, f64, bool)> = vec![
        (
            "spec match",
            vec![user(rc(s("KR"))), region("KR")],
            1.0,
            false,
        ),
        (
            "spec wins over input",
            vec![region("KR"), user(rc(s("US"))), reg("US")],
            -1.0,
            false,
        ),
        (
            "input match",
            vec![user(rc(s("KR"))), reg("KR")],
            1.0,
            false,
        ),
        (
            "input mismatch",
            vec![user(rc(s("US"))), reg("KR")],
            -1.0,
            false,
        ),
        ("no criterion", vec![user(rc(s("KR")))], -1.0, true),
        (
            "non-string user-region",
            vec![user(rc(123isize)), region("KR")],
            -1.0,
            true,
        ),
    ];
    for (name, specs, want, want_err) in cases {
        let (v, err, some) = call(is_region, &ctx, &specs);
        assert!(
            v == want && err == want_err && some == want_err,
            "{name}: {v}"
        );
    }
}

// rule_is_user_in_percentage_test.go
#[test]
fn test_is_user_in_percentage_rule() {
    let ctx = MapContext::new();
    let id = || lit("user-id", s("user-123"));
    let pin_ = |v: Rc<dyn Any>| lit_rc("percentage", v);
    let h = hash_percentage("user-123");
    let cases: Vec<(&str, Vec<Rc<dyn Spec>>, f64, bool)> = vec![
        ("spec 100%", vec![pct(1.0), id()], 1.0, false),
        ("spec 0%", vec![id(), pct(0.0)], -1.0, false),
        (
            "input just above hash",
            vec![id(), pin_(rc(h + 0.01))],
            1.0,
            false,
        ),
        ("input equal to hash", vec![id(), pin_(rc(h))], -1.0, false),
        ("int64 literal", vec![id(), pin_(rc(1i64))], 1.0, false),
        ("no criterion", vec![id()], -1.0, true),
        (
            "non-string user-id",
            vec![lit("user-id", 123isize), pct(1.0)],
            -1.0,
            true,
        ),
    ];
    for (name, specs, want, want_err) in cases {
        let (v, err, some) = call(is_user_in_percentage, &ctx, &specs);
        assert!(
            v == want && err == want_err && some == want_err,
            "{name}: {v}"
        );
    }
}

// same_attr_test.go
#[test]
fn test_same_attr() {
    let ctx = MapContext::new();
    let attrs = || {
        lit(
            "attributes",
            attrs_of(vec![
                ("tags", rc(vec![rc(s("a"))] as AnyList)),
                ("meta", rc(AnyMap::new())),
                ("plan", rc(s("pro"))),
                ("nothing", nil()),
            ]),
        )
    };
    let key = |k: &str| lit("key", s(k));
    let val = |v: Rc<dyn Any>| lit_rc("value", v);
    let cases: Vec<(&str, Vec<Rc<dyn Spec>>, f64)> = vec![
        (
            "slice attribute vs slice",
            vec![attrs(), key("tags"), val(rc(vec![rc(s("a"))] as AnyList))],
            -1.0,
        ),
        (
            "map attribute vs map",
            vec![attrs(), key("meta"), val(rc(AnyMap::new()))],
            -1.0,
        ),
        (
            "missing key vs nil",
            vec![attrs(), key("absent"), val(nil())],
            -1.0,
        ),
        (
            "present nil vs nil",
            vec![attrs(), key("nothing"), val(nil())],
            1.0,
        ),
        (
            "present nil vs string",
            vec![attrs(), key("nothing"), val(rc(s("x")))],
            -1.0,
        ),
        (
            "different type",
            vec![attrs(), key("plan"), val(rc(1isize))],
            -1.0,
        ),
        (
            "same string",
            vec![attrs(), key("plan"), val(rc(s("pro")))],
            1.0,
        ),
    ];
    for (name, specs, want) in cases {
        assert_eq!(call(has_attribute, &ctx, &specs).0, want, "{name}");
    }
}

// spec_of_test.go
#[test]
fn test_spec_of() {
    let specs = vec![lit("user-region", s("KR")), region("KR")];
    let got = spec_of::<RegionSpec>(&specs).unwrap();
    assert!(std::ptr::eq(
        got as *const RegionSpec as *const u8,
        Rc::as_ptr(&specs[1]) as *const u8
    ));
    assert!(spec_of::<PercentageSpec>(&specs).is_none());
    assert!(spec_of::<RegionSpec>(&[]).is_none());
}

// test_attribute_spec_name_test.go
#[test]
fn test_attribute_spec_spec_name() {
    let sp = AttributeSpec {
        key: s("beta"),
        value: rc(true),
    };
    assert_eq!(sp.spec_name(), "AttributeSpec");
}

// test_attribute_spec_validate_test.go
#[test]
fn test_attribute_spec_validate() {
    assert!(AttributeSpec {
        key: s(""),
        value: rc(true)
    }
    .validate()
    .is_err());
    assert!(AttributeSpec {
        key: s("beta"),
        value: rc(true)
    }
    .validate()
    .is_ok());
}

// test_build_feature_context_test.go
#[test]
fn test_build_feature_context() {
    let uc = UserContext {
        user: rc(s("someUser")),
        id: s("u-1"),
        region: s("KR"),
        attributes: attrs_of(vec![("beta", rc(true))]),
    };
    let ctx = build_feature_context("myFeature", &uc);
    let get = |k: &str| ctx.get(k).unwrap_or_else(|| panic!("{k} not set"));
    assert_eq!(
        get("featureName").downcast_ref::<String>().unwrap(),
        "myFeature"
    );
    assert!(Rc::ptr_eq(&get("user"), &uc.user));
    assert_eq!(get("id").downcast_ref::<String>().unwrap(), "u-1");
    assert_eq!(get("region").downcast_ref::<String>().unwrap(), "KR");
    assert!(get("attributes").downcast_ref::<AnyMap>().is_some());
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

fn cycle_graph() -> Graph {
    let g = Graph::new("feature:cycle");
    let a = g.rule(cycle_a).unwrap();
    let b = g.counter(cycle_b).unwrap();
    b.attacks(&a).unwrap();
    a.attacks(&b).unwrap();
    g
}

fn beta_graph(name: &str) -> Graph {
    let g = Graph::new(name);
    g.rule(is_beta_user)
        .unwrap()
        .with_spec(p("beta", &["attributes", "beta"]))
        .unwrap();
    g
}

fn beta_ctx(beta: bool) -> UserContext {
    UserContext {
        attributes: attrs_of(vec![("beta", rc(beta))]),
        ..Default::default()
    }
}

// test_flags_evaluate_trace_branches_test.go
#[test]
fn test_flags_evaluate_trace_branches() {
    // NotRegistered
    let flags = new_flags();
    let e = flags
        .evaluate_trace("missing", &UserContext::default())
        .unwrap_err();
    assert_eq!(e.to_string(), "feature not registered: missing");
    // GraphError
    let mut flags = new_flags();
    flags.register("cycle", cycle_graph());
    assert!(flags
        .evaluate_trace("cycle", &UserContext::default())
        .is_err());
    // EmptyGraph
    let mut flags = new_flags();
    flags.register("empty", Graph::new("feature:empty"));
    let result = flags
        .evaluate_trace("empty", &UserContext::default())
        .unwrap();
    assert!(!result.enabled);
    assert_eq!(result.verdict, -1.0);
    assert_eq!(result.name, "empty");
    // Disabled
    let mut flags = new_flags();
    flags.register("dark-mode-off", beta_graph("feature:dark-mode-off"));
    assert!(
        !flags
            .evaluate_trace("dark-mode-off", &beta_ctx(false))
            .unwrap()
            .enabled
    );
}

// test_flags_evaluate_trace_test.go
#[test]
fn test_flags_evaluate_trace() {
    let mut flags = new_flags();
    flags.register("dark-mode", beta_graph("feature:dark-mode"));
    let result = flags.evaluate_trace("dark-mode", &beta_ctx(true)).unwrap();
    assert!(result.enabled);
    assert!(!result.trace.is_empty());
}

// test_flags_is_enabled_branches_test.go
#[test]
fn test_flags_is_enabled_branches() {
    let mut flags = new_flags();
    flags.register("cycle", cycle_graph());
    assert!(
        flags.is_enabled("cycle", &UserContext::default()).is_err(),
        "GraphError"
    );
    let mut flags = new_flags();
    flags.register("empty", Graph::new("feature:empty"));
    assert!(
        !flags.is_enabled("empty", &UserContext::default()).unwrap(),
        "EmptyGraph"
    );
}

// test_flags_is_enabled_disabled_test.go
#[test]
fn test_flags_is_enabled_disabled() {
    let mut flags = new_flags();
    flags.register("dark-mode", beta_graph("feature:dark-mode"));
    assert!(!flags.is_enabled("dark-mode", &beta_ctx(false)).unwrap());
}

// test_flags_is_enabled_legacy_defeat_test.go
#[test]
fn test_flags_is_enabled_legacy_defeat() {
    let g = Graph::new("feature:dark-mode");
    let beta = g
        .rule(is_beta_user)
        .unwrap()
        .with_spec(p("beta", &["attributes", "beta"]))
        .unwrap();
    let legacy = g
        .counter(is_legacy_browser)
        .unwrap()
        .with_spec(p("legacy-browser", &["attributes", "legacy_browser"]))
        .unwrap();
    let internal = g
        .except(is_internal_staff)
        .unwrap()
        .with_spec(p("internal", &["attributes", "internal"]))
        .unwrap();
    legacy.attacks(&beta).unwrap();
    internal.attacks(&legacy).unwrap();
    let mut flags = new_flags();
    flags.register("dark-mode", g);
    // beta + legacy + internal → internal defeats legacy → enabled
    let ctx = UserContext {
        attributes: attrs_of(vec![
            ("beta", rc(true)),
            ("legacy_browser", rc(true)),
            ("internal", rc(true)),
        ]),
        ..Default::default()
    };
    assert!(flags.is_enabled("dark-mode", &ctx).unwrap());
}

// test_flags_is_enabled_test.go
#[test]
fn test_flags_is_enabled() {
    let mut flags = new_flags();
    flags.register("dark-mode", beta_graph("feature:dark-mode"));
    assert!(flags.is_enabled("dark-mode", &beta_ctx(true)).unwrap());
}

// test_flags_is_enabled_unregistered_test.go
#[test]
fn test_flags_is_enabled_unregistered() {
    assert!(new_flags()
        .is_enabled("nonexistent", &UserContext::default())
        .is_err());
}

fn two_flags() -> Flags {
    let mut flags = new_flags();
    flags.register("a", beta_graph("feature:a"));
    let g2 = Graph::new("feature:b");
    g2.rule(is_region)
        .unwrap()
        .with_spec(p("user-region", &["region"]))
        .unwrap()
        .with_spec(RegionSpec { region: s("KR") })
        .unwrap();
    flags.register("b", g2);
    flags
}

// test_flags_list_branches_test.go
#[test]
fn test_flags_list_branches() {
    let mut flags = new_flags();
    flags.register("cycle", cycle_graph());
    assert!(flags.list(&UserContext::default()).is_err(), "Error");
    let ctx = UserContext {
        region: s("US"),
        ..beta_ctx(false)
    };
    assert!(two_flags().list(&ctx).unwrap().is_empty(), "SomeDisabled");
    assert!(
        new_flags()
            .list(&UserContext::default())
            .unwrap()
            .is_empty(),
        "Empty"
    );
}

// test_flags_list_test.go
#[test]
fn test_flags_list() {
    let ctx = UserContext {
        region: s("KR"),
        ..beta_ctx(true)
    };
    assert_eq!(two_flags().list(&ctx).unwrap(), vec![s("a"), s("b")]);
}

// test_flags_percentage_deterministic_test.go
#[test]
fn test_flags_percentage_deterministic() {
    let g = Graph::new("feature:rollout");
    g.rule(is_user_in_percentage)
        .unwrap()
        .with_spec(p("user-id", &["id"]))
        .unwrap()
        .with_spec(PercentageSpec { percentage: 0.5 })
        .unwrap();
    let mut flags = new_flags();
    flags.register("rollout", g);
    let ctx = UserContext {
        id: s("user-42"),
        ..Default::default()
    };
    assert_eq!(
        flags.is_enabled("rollout", &ctx).unwrap(),
        flags.is_enabled("rollout", &ctx).unwrap()
    );
}

/// 등록된 그래프가 `g`와 같은 그래프인가. Rust `Graph`는 같음을 드러내지 않으므로, 원래
/// 그래프에 규칙을 더한 뒤 등록된 그래프의 결과 수가 늘었는지 본다.
fn same_graph(flags: &Flags, name: &str, g: &Graph) -> bool {
    let ctx: Rc<dyn Context> = Rc::new(MapContext::new());
    let before = flags.features[name].evaluate(&ctx, None).unwrap().len();
    g.rule(cycle_a).unwrap();
    flags.features[name].evaluate(&ctx, None).unwrap().len() == before + 1
}

// test_flags_register_test.go
#[test]
fn test_flags_register() {
    // New
    let mut flags = new_flags();
    let g = Graph::new("feature:a");
    flags.register("a", g.clone());
    assert_eq!(flags.order, vec![s("a")]);
    assert!(same_graph(&flags, "a", &g));
    // Overwrite
    let mut flags = new_flags();
    flags.register("a", Graph::new("feature:a-v1"));
    let g2 = Graph::new("feature:a-v2");
    flags.register("a", g2.clone());
    assert_eq!(flags.order, vec![s("a")]);
    assert!(same_graph(&flags, "a", &g2));
}

// test_has_attribute_branches_test.go
#[test]
fn test_has_attribute_branches() {
    let attrs = || pin("attributes", &["attributes"]);
    let ctx = ctx_of(vec![(
        "attributes",
        rc(attrs_of(vec![("plan", rc(s("pro")))])),
    )]);
    let (v, err, _) = call(has_attribute, &ctx, &[attrs()]);
    assert!(v == -1.0 && err, "NoCriterion");
    let ctx = ctx_of(vec![("attributes", rc(s("not-a-map")))]);
    let (v, err, _) = call(
        has_attribute,
        &ctx,
        &[attrs(), attr_spec("plan", rc(s("pro")))],
    );
    assert!(v == -1.0 && err, "NonMapAttributes");
}

// test_has_attribute_test.go
#[test]
fn test_has_attribute() {
    for (name, attr, want) in [
        ("match", attrs_of(vec![("plan", rc(s("pro")))]), 1.0),
        ("mismatch", attrs_of(vec![("plan", rc(s("free")))]), -1.0),
        ("missing", AnyMap::new(), -1.0),
    ] {
        let ctx = ctx_of(vec![("attributes", rc(attr))]);
        let specs = [
            pin("attributes", &["attributes"]),
            attr_spec("plan", rc(s("pro"))),
        ];
        assert_eq!(call(has_attribute, &ctx, &specs).0, want, "{name}");
    }
}

// test_hash_percentage_deterministic_test.go
#[test]
fn test_hash_percentage_deterministic() {
    assert_eq!(hash_percentage("user-abc"), hash_percentage("user-abc"));
}

// test_hash_percentage_distribution_test.go
#[test]
fn test_hash_percentage_distribution() {
    let (n, buckets) = (10000usize, 10usize);
    let mut counts = vec![0usize; buckets];
    for i in 0..n {
        let h = hash_percentage(&format!("user-{i}"));
        let bucket = ((h * buckets as f64) as usize).min(buckets - 1);
        counts[bucket] += 1;
    }
    let expected = n as f64 / buckets as f64;
    for (i, c) in counts.iter().enumerate() {
        let deviation = (*c as f64 - expected).abs() / expected;
        assert!(
            deviation <= 0.25,
            "bucket {i}: {c} ({:.1}% deviation)",
            deviation * 100.0
        );
    }
}

// test_hash_percentage_range_test.go; Go FNV-1a 32 값과 같음도 본다.
#[test]
fn test_hash_percentage_range() {
    for i in 0..1000 {
        let h = hash_percentage(&format!("user-{i}"));
        assert!(
            (0.0..1.0).contains(&h),
            "out of range [0,1): {h} for user-{i}"
        );
    }
    // FNV-1a 32("") = 0x811c9dc5, FNV-1a 32("a") = 0xe40c292c.
    assert_eq!(
        hash_percentage(""),
        f64::from(0x811c_9dc5u32) / 4_294_967_296.0
    );
    assert_eq!(
        hash_percentage("a"),
        f64::from(0xe40c_292cu32) / 4_294_967_296.0
    );
}

/// attributes 경로 bool 규칙 공통(test_is_*_test.go, test_is_*_branches_test.go).
fn check_attr_bool_rule(rule: RuleFn, name: &str, key: &str) {
    let specs = [pin(name, &["attributes", key])];
    for (case, attr, want) in [
        ("set", attrs_of(vec![(key, rc(true))]), 1.0),
        ("unset", attrs_of(vec![(key, rc(false))]), -1.0),
        ("no attr", AnyMap::new(), -1.0),
    ] {
        let ctx = ctx_of(vec![("attributes", rc(attr))]);
        assert_eq!(call(rule, &ctx, &specs).0, want, "{name} {case}");
    }
    let ctx = ctx_of(vec![("attributes", rc(s("not-a-map")))]);
    assert_eq!(
        call(rule, &ctx, &specs),
        (-1.0, false, false),
        "{name} non-map"
    );
    let ctx = ctx_of(vec![(
        "attributes",
        rc(attrs_of(vec![(key, rc(s("yes")))])),
    )]);
    assert_eq!(
        call(rule, &ctx, &specs),
        (-1.0, true, true),
        "{name} non-bool"
    );
}

// test_is_beta_user_test.go, test_is_beta_user_branches_test.go
#[test]
fn test_is_beta_user() {
    check_attr_bool_rule(is_beta_user, "beta", "beta");
}

// test_is_internal_staff_test.go, test_is_internal_staff_branches_test.go
#[test]
fn test_is_internal_staff() {
    check_attr_bool_rule(is_internal_staff, "internal", "internal");
}

// test_is_legacy_browser_test.go, test_is_legacy_browser_branches_test.go
#[test]
fn test_is_legacy_browser() {
    check_attr_bool_rule(is_legacy_browser, "legacy-browser", "legacy_browser");
}

// test_is_region_branches_test.go
#[test]
fn test_is_region_branches() {
    let user = || pin("user-region", &["region"]);
    let ctx = ctx_of(vec![("region", rc(s("KR")))]);
    let (v, err, _) = call(is_region, &ctx, &[user()]);
    assert!(v == -1.0 && err, "NoCriterion");
    let ctx = ctx_of(vec![("region", rc(123isize))]);
    let (v, err, _) = call(is_region, &ctx, &[user(), region("KR")]);
    assert!(v == -1.0 && err, "NonStringRegion");
}

// test_is_region_test.go
#[test]
fn test_is_region() {
    for (name, r, back, want) in [("match", "KR", "KR", 1.0), ("mismatch", "US", "KR", -1.0)] {
        let ctx = ctx_of(vec![("region", rc(s(r)))]);
        assert_eq!(
            call(
                is_region,
                &ctx,
                &[pin("user-region", &["region"]), region(back)]
            )
            .0,
            want,
            "{name}"
        );
    }
}

// test_is_user_in_percentage_branches_test.go
#[test]
fn test_is_user_in_percentage_branches() {
    let id = || pin("user-id", &["id"]);
    let ctx = ctx_of(vec![("id", rc(s("user-123")))]);
    let (v, err, _) = call(is_user_in_percentage, &ctx, &[id()]);
    assert!(v == -1.0 && err, "NoCriterion");
    let ctx = ctx_of(vec![("id", rc(123isize))]);
    let (v, err, _) = call(is_user_in_percentage, &ctx, &[id(), pct(1.0)]);
    assert!(v == -1.0 && err, "NonStringID");
}

// test_is_user_in_percentage_test.go
#[test]
fn test_is_user_in_percentage() {
    let h = hash_percentage("user-123");
    let ctx = ctx_of(vec![("id", rc(s("user-123")))]);
    let id = || pin("user-id", &["id"]);
    assert_eq!(
        call(is_user_in_percentage, &ctx, &[id(), pct(1.0)]).0,
        1.0,
        "100% rollout"
    );
    assert_eq!(
        call(is_user_in_percentage, &ctx, &[id(), pct(0.0)]).0,
        -1.0,
        "0% rollout"
    );
    let got3 = call(is_user_in_percentage, &ctx, &[id(), pct(h + 0.01)]).0;
    let got4 = call(is_user_in_percentage, &ctx, &[id(), pct(h + 0.01)]).0;
    assert_eq!(got3, got4, "deterministic");
}

// test_percentage_spec_name_test.go
#[test]
fn test_percentage_spec_spec_name() {
    assert_eq!(
        PercentageSpec { percentage: 0.5 }.spec_name(),
        "PercentageSpec"
    );
}

// test_percentage_spec_validate_test.go
#[test]
fn test_percentage_spec_validate() {
    assert!(PercentageSpec { percentage: -0.1 }.validate().is_err());
    assert!(PercentageSpec { percentage: 1.1 }.validate().is_err());
    assert!(PercentageSpec { percentage: 0.5 }.validate().is_ok());
}

// test_region_spec_name_test.go
#[test]
fn test_region_spec_spec_name() {
    assert_eq!(RegionSpec { region: s("KR") }.spec_name(), "RegionSpec");
}

// test_region_spec_validate_test.go
#[test]
fn test_region_spec_validate() {
    assert!(RegionSpec { region: s("") }.validate().is_err());
    assert!(RegionSpec { region: s("KR") }.validate().is_ok());
}
