use std::any::Any;
use std::collections::HashMap;
use std::error::Error;
use std::rc::Rc;
use std::sync::Mutex;

use tangine::{Context, Graph, MapContext, Spec, TraceEntry};

use super::authz_graph::AUTHZ_GRAPH;
use super::check_input::check_input;
use super::denial_reason::denial_reason;
use super::init::global_policy;
use super::rule_authz_disabled::authz_disabled;
use super::rule_deny_by_default::deny_by_default;
use super::rule_policy_allows::policy_allows;
use super::*;
use crate::internal::testutil::lit;
use crate::internal::AnyMap;
use tangine::{arg, RuleFn};

/// 환경 변수와 전역 상태를 건드리는 시험을 한 줄로 세운다(Go `t.Setenv`는 병렬 시험을 막는다).
static SERIAL: Mutex<()> = Mutex::new(());

type RuleOut = Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>;

fn serial() -> std::sync::MutexGuard<'static, ()> {
    SERIAL.lock().unwrap_or_else(|e| e.into_inner())
}

fn set_env(k: &str, v: &str) {
    std::env::set_var(k, v);
}

/// 근거가 오류이면 그 메시지.
fn ev_msg(ev: &Option<Rc<dyn Any>>) -> Option<String> {
    ev.as_ref()?
        .downcast_ref::<Box<dyn Error>>()
        .map(|e| e.to_string())
}

fn base() -> Vec<Rc<dyn Spec>> {
    vec![
        lit("action", "TestOp".to_string()),
        lit("resource", "test".to_string()),
    ]
}

fn with(mut s: Vec<Rc<dyn Spec>>, more: Vec<Rc<dyn Spec>>) -> Vec<Rc<dyn Spec>> {
    s.extend(more);
    s
}

fn ok_rule(_: &dyn Context, _: &[Rc<dyn Spec>]) -> RuleOut {
    Ok((1.0, None))
}

fn no_rule(_: &dyn Context, _: &[Rc<dyn Spec>]) -> RuleOut {
    Ok((1.0, None))
}

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/authz"))
        .unwrap();
}

#[test]
fn test_authz_graph() {
    let _g = serial();
    assert_eq!(
        ev_msg(&Some(denial_reason(&[]))).as_deref(),
        Some("forbidden")
    );
    let cyclic = Graph::new("cyclic");
    let a = cyclic.rule(ok_rule).unwrap();
    let b = cyclic.counter(no_rule).unwrap();
    a.attacks(&b).unwrap();
    b.attacks(&a).unwrap();
    // 그래프는 스레드마다 하나라 이 시험 안에서만 바뀐다.
    let saved = AUTHZ_GRAPH.with(|g| g.replace(cyclic));
    let (v, ev) = check(&MapContext::new(), &[]).unwrap();
    AUTHZ_GRAPH.with(|g| g.replace(saved));
    assert!(v == -1.0 && ev_msg(&ev).is_some(), "evaluation error: {v}");
}

#[test]
fn test_check_input() {
    let base = || {
        vec![
            lit("action", "Read".to_string()),
            lit("resource", "gig".to_string()),
        ]
    };
    let err_cases: Vec<(&str, Vec<Rc<dyn Spec>>)> = vec![
        ("missing action", vec![]),
        ("missing resource", vec![lit("action", "Read".to_string())]),
        (
            "mistyped resource-id",
            with(base(), vec![lit("resource-id", 9i64)]),
        ),
        (
            "mistyped owners",
            with(base(), vec![lit("owners", AnyMap::new())]),
        ),
    ];
    for (name, specs) in err_cases {
        assert!(check_input(&MapContext::new(), &specs).is_err(), "{name}");
    }

    check_input(&MapContext::new(), &base()).unwrap();
}

#[test]
fn test_check() {
    let _guard = serial();
    let ctx = MapContext::new();
    set_env("DISABLE_AUTHZ", "");
    assert!(init(None, vec![]).is_err());
    let (v, ev) = check(&ctx, &base()).unwrap();
    assert_eq!(v, -1.0);
    assert_eq!(ev_msg(&ev).as_deref(), Some("authz not initialized"));

    struct Claim(i64);
    fn owner(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> RuleOut {
        let action = arg::<String>(ctx, specs, "action")?;
        let resource = arg::<String>(ctx, specs, "resource")?;
        let id = arg::<String>(ctx, specs, "resource-id")?;
        let owners = arg::<HashMap<String, AnyMap>>(ctx, specs, "owners")?;
        let claim = arg::<Rc<dyn Any>>(ctx, specs, "claim")?;
        let uid = claim
            .downcast_ref::<Claim>()
            .ok_or("missing custom claim")?
            .0;
        if ctx.get("trusted").is_none()
            || action != "TestOp"
            || owners[&resource][&id].downcast_ref::<i64>() != Some(&uid)
        {
            return Ok((-1.0, None));
        }
        Ok((1.0, Some(Rc::new("matched"))))
    }
    init(Some(owner), vec![]).unwrap();
    let owners = HashMap::from([(
        "test".to_owned(),
        AnyMap::from([("9".into(), Rc::new(42i64) as Rc<dyn Any>)]),
    )]);
    let args = with(
        base(),
        vec![
            lit("resource-id", "9".to_owned()),
            lit("claim", Claim(42)),
            lit("owners", owners),
        ],
    );
    assert_eq!(check(&ctx, &args).unwrap().0, -1.0);
    ctx.set("trusted", Rc::new(true));
    let (v, ev) = check(&ctx, &args).unwrap();
    assert!(v == 1.0 && ev.is_none());
    assert!(init(None, vec![]).is_err());
}

#[test]
fn invalid_input_and_bypass_do_not_call_the_policy() {
    let _guard = serial();
    set_env("DISABLE_AUTHZ", "");
    let ctx = MapContext::new();
    init(
        Some(|ctx, _| {
            ctx.set("called", Rc::new(true));
            Ok((1.0, None))
        }),
        vec![],
    )
    .unwrap();
    for bad in [
        vec![],
        vec![lit("action", "A".to_owned())],
        with(base(), vec![lit("resource-id", 5i64)]),
        with(base(), vec![lit("owners", AnyMap::new())]),
    ] {
        let (v, ev) = check(&ctx, &bad).unwrap();
        assert!(v == -1.0 && ev_msg(&ev).is_some());
    }
    set_env("DISABLE_AUTHZ", "1");
    assert_eq!(check(&ctx, &[]).unwrap().0, 1.0);
    assert_eq!(check(&ctx, &base()).unwrap().0, 1.0);
    set_env("DISABLE_AUTHZ", "");
    assert!(ctx.get("called").is_none());
    assert_eq!(check(&ctx, &base()).unwrap().0, 1.0);
    assert!(ctx.get("called").is_some());
    assert!(init(None, vec![]).is_err());
}

#[test]
fn only_exact_allow_without_errors_authorizes() {
    let _guard = serial();
    set_env("DISABLE_AUTHZ", "");
    let ctx = MapContext::new();
    let cases: [(RuleFn, &str); 9] = [
        (|_, _| Ok((-1.0, None)), "forbidden"),
        (|_, _| Ok((0.0, None)), "forbidden"),
        (|_, _| Ok((0.99, None)), "forbidden"),
        (|_, _| Ok((1.01, None)), "forbidden"),
        (|_, _| Ok((f64::NAN, None)), "forbidden"),
        (|_, _| Ok((f64::INFINITY, None)), "forbidden"),
        (|_, _| Err("policy failed".into()), "policy failed"),
        (
            |_, _| Ok((1.0, Some(Rc::new(Box::<dyn Error>::from("bad evidence"))))),
            "bad evidence",
        ),
        (|_, _| panic!("boom"), "authz host rule panicked"),
    ];
    for (rule, reason) in cases {
        init(Some(rule), vec![]).unwrap();
        let (v, ev) = check(&ctx, &base()).unwrap();
        assert_eq!(v, -1.0);
        assert_eq!(ev_msg(&ev).as_deref(), Some(reason));
    }
    assert!(init(None, vec![]).is_err());
}

#[test]
fn test_denial_reason() {
    let cause: Rc<dyn Any> = Rc::new(Box::<dyn Error>::from("policy said no"));
    let entry = |role: &str, ev: Option<Rc<dyn Any>>| TraceEntry {
        role: role.into(),
        evidence: ev,
        ..Default::default()
    };
    let cases = vec![
        ("empty trace", vec![], "forbidden"),
        (
            "error on another role",
            vec![entry("rule", Some(cause.clone()))],
            "forbidden",
        ),
        (
            "counter without error",
            vec![entry("counter", Some(Rc::new("text".to_string())))],
            "forbidden",
        ),
        (
            "counter error",
            vec![entry("rule", None), entry("counter", Some(cause.clone()))],
            "policy said no",
        ),
    ];
    for (name, trace, want) in cases {
        assert_eq!(
            ev_msg(&Some(denial_reason(&trace))).as_deref(),
            Some(want),
            "{name}"
        );
    }
}

#[test]
fn test_init() {
    let _g = serial();
    let maps = vec![OwnershipMapping {
        resource: "gig".into(),
        table: "gigs".into(),
        column: "client_id".into(),
    }];

    set_env("DISABLE_AUTHZ", "1");
    init(None, maps.clone()).unwrap();
    assert_eq!(ownerships().len(), 1);
    assert!(global_policy().is_none());
    init(Some(ok_rule), maps).unwrap();
    set_env("DISABLE_AUTHZ", "");
    assert_eq!(check(&MapContext::new(), &base()).unwrap().0, 1.0);
    assert!(global_policy().is_some());
    assert!(init(None, vec![]).is_err());
    assert!(global_policy().is_none());
    assert!(ownerships().is_empty());
}

#[test]
fn test_ownerships() {
    let _g = serial();
    set_env("DISABLE_AUTHZ", "1");
    let m = |r: &str, t: &str, c: &str| OwnershipMapping {
        resource: r.into(),
        table: t.into(),
        column: c.into(),
    };
    init(
        None,
        vec![
            m("gig", "gigs", "client_id"),
            m("proposal", "proposals", "freelancer_id"),
        ],
    )
    .unwrap();
    let got = ownerships();
    assert!(
        got.len() == 2 && got[1].column == "freelancer_id",
        "{got:?}"
    );
    set_env("DISABLE_AUTHZ", "");
    assert!(init(None, vec![]).is_err());
}

#[test]
fn test_authz_disabled() {
    let cases: Vec<(&str, Option<bool>, f64)> = vec![
        ("disabled", Some(true), 1.0),
        ("enabled", Some(false), -1.0),
        ("no fact", None, -1.0),
    ];
    for (name, fact, want) in cases {
        let ctx = MapContext::new();
        if let Some(b) = fact {
            ctx.set("disabled", Rc::new(b));
        }
        let (got, ev) = authz_disabled(&ctx, &[]).unwrap();
        assert!(got == want && ev.is_none(), "{name}");
    }
}

#[test]
fn test_deny_by_default() {
    let (got, ev) = deny_by_default(&MapContext::new(), &[]).unwrap();
    assert!(got == 1.0 && ev.is_none());
}

#[test]
fn test_policy_allows() {
    let facts = MapContext::new();
    assert_eq!(policy_allows(&facts, &[]).unwrap().0, -1.0);
    facts.set("policy-verdict", Rc::new(1.0));
    assert_eq!(policy_allows(&facts, &[]).unwrap().0, 1.0);
    facts.set("policy-error", Rc::new(Box::<dyn Error>::from("bad input")));
    let (v, ev) = policy_allows(&facts, &[]).unwrap();
    assert_eq!(v, -1.0);
    assert_eq!(ev_msg(&ev).as_deref(), Some("bad input"));
}
