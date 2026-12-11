use std::any::Any;
use std::collections::HashMap;
use std::error::Error;
use std::rc::Rc;
use std::sync::Mutex;

use toulmin::{Context, Graph, MapContext, Spec, TraceEntry};

use super::authz_graph::AUTHZ_GRAPH;
use super::check_input::check_input;
use super::denial_reason::denial_reason;
use super::init::{GLOBAL_OWNERSHIPS, GLOBAL_POLICY};
use super::rule_authz_disabled::authz_disabled;
use super::rule_deny_by_default::deny_by_default;
use super::rule_policy_allows::policy_allows;
use super::*;
use crate::internal::testutil::{lit, lit_rc};
use crate::internal::AnyMap;

/// 환경 변수와 전역 상태를 건드리는 시험을 한 줄로 세운다(Go `t.Setenv`는 병렬 시험을 막는다).
static SERIAL: Mutex<()> = Mutex::new(());

type RuleOut = Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>;

fn serial() -> std::sync::MutexGuard<'static, ()> {
    SERIAL.lock().unwrap_or_else(|e| e.into_inner())
}

fn set_env(k: &str, v: &str) {
    std::env::set_var(k, v);
}

fn set_policy(p: &str) {
    *GLOBAL_POLICY.write().unwrap() = p.to_string();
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

    // defaults
    let (input, owners) = check_input(&MapContext::new(), &base()).unwrap();
    assert!(owners.is_empty());
    let claims = input["claims"]
        .downcast_ref::<AnyMap>()
        .expect("claims map");
    assert!(claims.is_empty());
    let s = |k: &str| input[k].downcast_ref::<String>().cloned().unwrap();
    assert_eq!(
        (s("action"), s("resource"), s("resource_id")),
        ("Read".into(), "gig".into(), "".into())
    );

    // values
    let claim = AnyMap::from([("user_id".to_string(), Rc::new(42i64) as Rc<dyn Any>)]);
    let lookup = HashMap::from([(
        "gig".to_string(),
        AnyMap::from([("9".to_string(), Rc::new(42i64) as Rc<dyn Any>)]),
    )]);
    let specs = with(
        base(),
        vec![
            lit("resource-id", "9".to_string()),
            lit("claim", claim),
            lit("owners", lookup),
        ],
    );
    let (input, owners) = check_input(&MapContext::new(), &specs).unwrap();
    assert_eq!(owners["gig"]["9"].downcast_ref::<i64>(), Some(&42));
    let got = input["claims"].downcast_ref::<AnyMap>().unwrap();
    assert_eq!(got["user_id"].downcast_ref::<i64>(), Some(&42));
    assert_eq!(input["resource_id"].downcast_ref::<String>().unwrap(), "9");
}

#[test]
fn test_check() {
    let _g = serial();
    let ctx = MapContext::new();
    let good = serde_json::json!({"user_id": 1, "email": "x@y.z", "role": "admin", "org_id": 42});
    let msg = |specs: &[Rc<dyn Spec>]| {
        let (v, ev) = check(&ctx, specs).unwrap();
        (v, ev_msg(&ev))
    };

    // DISABLE_AUTHZ=1 bypasses even an uninitialized policy.
    set_env("DISABLE_AUTHZ", "1");
    set_policy("");
    assert_eq!(msg(&[]), (1.0, None), "disabled");
    set_env("DISABLE_AUTHZ", "");

    // Not initialized.
    assert_eq!(msg(&base()), (-1.0, Some("authz not initialized".into())));

    // Claim passthrough: struct(JSON 값), 포인터(한 겹 더 싼 Rc), nil.
    set_policy("package authz\n\ndefault allow := false\n\nallow if {\n\tinput.action == \"TestOp\"\n\tinput.claims.user_id == 1\n\tinput.claims.org_id == 42\n\tinput.claims.role == \"admin\"\n}\n");
    assert_eq!(
        msg(&with(base(), vec![lit("claim", good.clone())])),
        (1.0, None),
        "struct claim"
    );
    let ptr: Rc<dyn Any> = Rc::new(Rc::new(good) as Rc<dyn Any>);
    assert_eq!(
        msg(&with(base(), vec![lit_rc("claim", ptr)])),
        (1.0, None),
        "pointer claim"
    );
    assert_eq!(msg(&base()), (-1.0, Some("forbidden".into())), "nil claim");

    // Input errors.
    let bad = |specs: Vec<Rc<dyn Spec>>, name: &str| {
        let (v, ev) = msg(&specs);
        assert!(v == -1.0 && ev.is_some(), "{name}: {v} {ev:?}");
    };
    bad(vec![], "missing action");
    bad(vec![lit("action", "a".to_string())], "missing resource");
    bad(
        with(base(), vec![lit("resource-id", 9i64)]),
        "bad resource-id",
    );
    bad(
        with(base(), vec![lit("owners", AnyMap::new())]),
        "bad owners",
    );

    // Owners reach data.owners; resource-id reaches input.resource_id.
    set_policy("package authz\n\ndefault allow := false\n\nallow if {\n\tdata.owners.gig[input.resource_id] == input.claims.user_id\n}\n");
    let owned = vec![
        lit("action", "AcceptProposal".to_string()),
        lit("resource", "gig".to_string()),
        lit("resource-id", "99".to_string()),
        lit(
            "claim",
            AnyMap::from([("user_id".to_string(), Rc::new(42i64) as Rc<dyn Any>)]),
        ),
        lit(
            "owners",
            HashMap::from([(
                "gig".to_string(),
                AnyMap::from([("99".to_string(), Rc::new(42i64) as Rc<dyn Any>)]),
            )]),
        ),
    ];
    assert_eq!(msg(&owned), (1.0, None), "owner allow");

    // OPA eval failure (policy does not compile).
    set_policy("package authz\n\nallow if {");
    bad(base(), "eval failure");

    // Undefined allow → empty result set → forbidden.
    set_policy("package authz\n\nallow if {\n\tinput.action == \"other\"\n}\n");
    assert_eq!(msg(&base()), (-1.0, Some("forbidden".into())), "undefined");

    // Non-bool allow → forbidden.
    set_policy("package authz\n\nallow := \"yes\"\n");
    assert_eq!(msg(&base()), (-1.0, Some("forbidden".into())), "non-bool");
    set_policy("");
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
    init("", maps.clone()).unwrap();
    assert_eq!(GLOBAL_OWNERSHIPS.read().unwrap().len(), 1);
    assert_eq!(*GLOBAL_POLICY.read().unwrap(), "");
    set_env("DISABLE_AUTHZ", "");

    set_env("OPA_POLICY_PATH", "");
    assert!(
        init("", vec![]).is_err(),
        "expected error when no policy path"
    );

    let dir = std::env::temp_dir().join(format!("tangostd-authz-{}", std::process::id()));
    std::fs::create_dir_all(&dir).unwrap();
    let missing = dir.join("missing.rego");
    assert!(
        init(missing.to_str().unwrap(), vec![]).is_err(),
        "expected read error"
    );

    let policy = dir.join("policy.rego");
    std::fs::write(&policy, "package authz\n").unwrap();
    set_env("OPA_POLICY_PATH", policy.to_str().unwrap());
    init("", maps).unwrap();
    assert_eq!(*GLOBAL_POLICY.read().unwrap(), "package authz\n");

    set_env("OPA_POLICY_PATH", "");
    set_policy("");
    GLOBAL_OWNERSHIPS.write().unwrap().clear();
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
        "",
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
    GLOBAL_OWNERSHIPS.write().unwrap().clear();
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
    let input_err: Rc<dyn Any> = Rc::new(Box::<dyn Error>::from("bad input"));
    let input = AnyMap::from([
        (
            "action".to_string(),
            Rc::new("Read".to_string()) as Rc<dyn Any>,
        ),
        ("resource_id".to_string(), Rc::new("9".to_string())),
        (
            "claims".to_string(),
            Rc::new(AnyMap::from([(
                "user_id".to_string(),
                Rc::new(42i64) as Rc<dyn Any>,
            )])),
        ),
    ]);
    let owners = HashMap::from([(
        "gig".to_string(),
        AnyMap::from([("9".to_string(), Rc::new(42i64) as Rc<dyn Any>)]),
    )]);
    let cases: Vec<(&str, &str, bool, f64, &str)> = vec![
        ("not initialized", "", false, -1.0, "authz not initialized"),
        ("input error", "package authz\n\nallow := true\n", true, -1.0, "bad input"),
        ("eval failure", "package authz\n\nallow if {", false, -1.0, "OPA eval failed: "),
        ("undefined allow", "package authz\n\nallow if {\n\tinput.action == \"other\"\n}\n", false, -1.0, "forbidden"),
        ("non-bool allow", "package authz\n\nallow := \"yes\"\n", false, -1.0, "forbidden"),
        ("false allow", "package authz\n\nallow := false\n", false, -1.0, "forbidden"),
        (
            "owner allow",
            "package authz\n\nallow if {\n\tdata.owners.gig[input.resource_id] == input.claims.user_id\n}\n",
            false,
            1.0,
            "<nil>",
        ),
    ];
    for (name, policy, with_err, want, prefix) in cases {
        let ctx = MapContext::new();
        ctx.set("policy", Rc::new(policy.to_string()));
        ctx.set("input", Rc::new(input.clone()));
        ctx.set("owners", Rc::new(owners.clone()));
        if with_err {
            ctx.set("input-error", input_err.clone());
        }
        let (got, ev) = policy_allows(&ctx, &[]).unwrap();
        let ev = ev_msg(&ev).unwrap_or_else(|| "<nil>".into());
        assert!(
            got == want && ev.starts_with(prefix),
            "{name}: ({got}, {ev})"
        );
    }
}
