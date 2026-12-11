use std::any::Any;
use std::error::Error;
use std::rc::Rc;
use std::time::{Duration, SystemTime};

use toulmin::{Context, Graph, InSpec, MapContext, Spec};

use super::build_state_context::build_state_context;
use super::scalar_arg::scalar_arg;
use super::scalar_form::scalar_form;
use super::*;
use crate::internal::testutil::{at, lit, lit_rc};
use crate::internal::{nil, AnyMap};

type RuleOut = Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>;
type RuleFn = fn(&dyn Context, &[Rc<dyn Spec>]) -> RuleOut;

fn is_admin(_: &dyn Context, _: &[Rc<dyn Spec>]) -> RuleOut {
    Ok((1.0, None))
}

fn is_auth(_: &dyn Context, _: &[Rc<dyn Spec>]) -> RuleOut {
    Ok((1.0, None))
}

fn cycle_a(_: &dyn Context, _: &[Rc<dyn Spec>]) -> RuleOut {
    Ok((1.0, None))
}

fn cycle_b(_: &dyn Context, _: &[Rc<dyn Spec>]) -> RuleOut {
    Ok((1.0, None))
}

fn in_path(name: &str, key: &str) -> InSpec {
    InSpec {
        name: name.into(),
        path: vec![key.into()],
        ..Default::default()
    }
}

fn is_err(ev: &Option<Rc<dyn Any>>) -> bool {
    ev.as_ref().is_some_and(|e| e.is::<Box<dyn Error>>())
}

/// Go 시험의 `(got, ev)` 비교: verdict, 오류 근거 여부, 오류가 아니면 근거가 없어야 한다.
fn check_rule(
    f: RuleFn,
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
    want: f64,
    want_err: bool,
    name: &str,
) {
    let (got, ev) = f(ctx, specs).unwrap();
    let err = is_err(&ev);
    assert!(
        got == want && err == want_err && (want_err || ev.is_none()),
        "{name}: got ({got}, err={err}), want {want} err={want_err}"
    );
}

fn req() -> TransitionRequest {
    TransitionRequest {
        from: "pending".into(),
        to: "accepted".into(),
        event: "accept".into(),
    }
}

fn tctx(current: &str) -> TransitionContext {
    TransitionContext {
        current_state: current.into(),
        user: nil(),
        resource: nil(),
        metadata: AnyMap::new(),
        user_id: String::new(),
        resource_owner_id: String::new(),
    }
}

fn current_state_graph(name: &str) -> Graph {
    let g = Graph::new(name);
    g.rule(is_current_state)
        .and_then(|r| r.with_spec(in_path("from", "from")))
        .and_then(|r| r.with_spec(in_path("current-state", "currentState")))
        .unwrap();
    g
}

fn cyclic_graph() -> Graph {
    let g = Graph::new("proposal:accept");
    let a = g.rule(cycle_a).unwrap();
    let b = g.counter(cycle_b).unwrap();
    b.attacks(&a).unwrap();
    a.attacks(&b).unwrap();
    g
}

fn json(s: &str) -> serde_json::Value {
    serde_json::from_str(s).unwrap()
}

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/state"))
        .unwrap();
}

#[test]
fn test_mermaid() {
    let mut m = new_machine();
    let g1 = Graph::new("proposal:accept");
    g1.rule(is_current_state).unwrap();
    m.add("pending", "accept", "accepted", &g1);
    let g2 = Graph::new("proposal:reject");
    g2.rule(is_current_state).unwrap();
    m.add("pending", "reject", "rejected", &g2);
    let d = m.mermaid();
    assert!(d.contains("stateDiagram-v2"));
    assert!(d.contains("pending --> accepted : accept"));
    assert!(d.contains("pending --> rejected : reject"));
}

#[test]
fn test_mermaid_empty() {
    assert_eq!(new_machine().mermaid(), "stateDiagram-v2\n");
}

#[test]
fn test_is_current_state_rule() {
    let ctx = MapContext::new();
    ctx.set("from", Rc::new("pending".to_string()));
    ctx.set("currentState", Rc::new("pending".to_string()));
    let from = || at("from", &["from"]);
    let current = || at("current-state", &["currentState"]);
    let cases: Vec<(&str, Vec<Rc<dyn Spec>>, f64, bool)> = vec![
        ("match", vec![from(), current()], 1.0, false),
        (
            "mismatch",
            vec![lit("from", "draft".to_string()), current()],
            -1.0,
            false,
        ),
        ("from missing", vec![current()], -1.0, true),
        ("current-state missing", vec![from()], -1.0, true),
    ];
    for (name, specs, want, want_err) in cases {
        check_rule(is_current_state, &ctx, &specs, want, want_err, name);
    }
}

#[test]
fn test_is_expired_rule() {
    let past = SystemTime::now() - Duration::from_secs(3600);
    let future = SystemTime::now() + Duration::from_secs(3600);
    let ctx = MapContext::new();
    // Go는 구조체 필드 경로를 걷지만 Rust 경로는 map만 걷는다: 자원을 map으로 둔다.
    ctx.set(
        "resource",
        Rc::new(AnyMap::from([(
            "ExpiresAt".to_string(),
            Rc::new(past) as Rc<dyn Any>,
        )])),
    );
    let spec = |t| Rc::new(ExpirySpec { expires_at: t }) as Rc<dyn Spec>;
    let cases: Vec<(&str, Vec<Rc<dyn Spec>>, f64, bool)> = vec![
        (
            "ExpirySpec past",
            vec![lit("from", "x".to_string()), spec(past)],
            1.0,
            false,
        ),
        ("ExpirySpec future", vec![spec(future)], -1.0, false),
        (
            "ExpirySpec wins over input",
            vec![lit("expires-at", past), spec(future)],
            -1.0,
            false,
        ),
        (
            "in expires-at from ctx path",
            vec![at("expires-at", &["resource", "ExpiresAt"])],
            1.0,
            false,
        ),
        (
            "in expires-at future",
            vec![lit("expires-at", future)],
            -1.0,
            false,
        ),
        ("expires-at missing", vec![], -1.0, true),
        (
            "expires-at wrong type",
            vec![lit("expires-at", "tomorrow".to_string())],
            -1.0,
            true,
        ),
    ];
    for (name, specs, want, want_err) in cases {
        check_rule(is_expired, &ctx, &specs, want, want_err, name);
    }
}

#[test]
fn test_is_owner_rule() {
    let ctx = MapContext::new();
    ctx.set("userID", Rc::new("u1".to_string()));
    ctx.set("resourceOwnerID", Rc::new("u1".to_string()));
    let user_id = || at("user-id", &["userID"]);
    let owner = || at("resource-owner-id", &["resourceOwnerID"]);
    let cases: Vec<(&str, Vec<Rc<dyn Spec>>, f64, bool)> = vec![
        (
            "owner",
            vec![Rc::new(OwnerSpec {}), user_id(), owner()],
            1.0,
            false,
        ),
        (
            "not owner",
            vec![user_id(), lit("resource-owner-id", "u2".to_string())],
            -1.0,
            false,
        ),
        ("user-id missing", vec![owner()], -1.0, true),
        ("resource-owner-id missing", vec![user_id()], -1.0, true),
    ];
    for (name, specs, want, want_err) in cases {
        check_rule(is_owner, &ctx, &specs, want, want_err, name);
    }
}

#[test]
fn test_scalar_arg() {
    let cases: Vec<(&str, Vec<Rc<dyn Spec>>, &str, bool)> = vec![
        ("missing", vec![], "", true),
        ("nil", vec![lit_rc("id", nil())], "", false),
        (
            "not scalar",
            vec![lit("id", vec!["a".to_string()])],
            "",
            true,
        ),
        ("string", vec![lit("id", "u1".to_string())], "u1", false),
        ("int64", vec![lit("id", 5i64)], "5", false),
        ("json.Number", vec![lit("id", json("5"))], "5", false),
    ];
    for (name, specs, want, want_err) in cases {
        let r = scalar_arg(&MapContext::new(), &specs, "id");
        assert!(
            r.is_err() == want_err && r.as_deref().unwrap_or("") == want,
            "{name}: {:?}",
            r.map_err(|e| e.to_string())
        );
    }
}

#[test]
fn test_scalar_form() {
    // Go의 이름 붙은 형(role string, userID int64)과 uintptr은 Rust에 해당이 없어 뺐다.
    let cases: Vec<(Rc<dyn Any>, Option<&str>)> = vec![
        (Rc::new("u1".to_string()), Some("u1")),
        (Rc::new(String::new()), Some("")),
        (Rc::new("admin"), Some("admin")),
        (Rc::new(json("42")), Some("42")),
        (Rc::new(5isize), Some("5")),
        (Rc::new(-5i8), Some("-5")),
        (Rc::new(5i16), Some("5")),
        (Rc::new(5i32), Some("5")),
        (Rc::new(9007199254740993i64), Some("9007199254740993")),
        (Rc::new(5usize), Some("5")),
        (Rc::new(5u8), Some("5")),
        (Rc::new(5u16), Some("5")),
        (Rc::new(5u32), Some("5")),
        (Rc::new(u64::MAX), Some("18446744073709551615")),
        (Rc::new(0.1f32), Some("0.1")),
        (Rc::new(1234567f64), Some("1234567")),
        (Rc::new(5.5f64), Some("5.5")),
        (nil(), None),
        (Rc::new(true), None),
        (Rc::new(vec!["5".to_string()]), None),
        (Rc::new(json("true")), None),
        (Rc::new(Box::new(0i64)), None),
    ];
    for (i, (v, want)) in cases.into_iter().enumerate() {
        assert_eq!(scalar_form(v.as_ref()).as_deref(), want, "case {i}");
    }
}

#[test]
fn test_build_state_context() {
    let r = TransitionRequest {
        from: "draft".into(),
        to: "published".into(),
        event: "publish".into(),
    };
    let tc = TransitionContext {
        current_state: "draft".into(),
        user: Rc::new("alice".to_string()),
        resource: Rc::new("doc-1".to_string()),
        metadata: AnyMap::from([("k".to_string(), Rc::new("v".to_string()) as Rc<dyn Any>)]),
        user_id: "u-1".into(),
        resource_owner_id: "u-1".into(),
    };
    let ctx = build_state_context(&r, &tc);
    let cases = [
        ("from", "draft"),
        ("to", "published"),
        ("event", "publish"),
        ("currentState", "draft"),
        ("user", "alice"),
        ("resource", "doc-1"),
        ("userID", "u-1"),
        ("resourceOwnerID", "u-1"),
    ];
    for (key, want) in cases {
        let v = ctx
            .get(key)
            .unwrap_or_else(|| panic!("key {key:?} not set"));
        assert_eq!(
            v.downcast_ref::<String>().map(String::as_str),
            Some(want),
            "{key}"
        );
    }
    let md = ctx.get("metadata").expect("metadata not set");
    let m = md.downcast_ref::<AnyMap>().expect("metadata map");
    assert_eq!(m["k"].downcast_ref::<String>().unwrap(), "v");
}

#[test]
fn test_expiry_spec() {
    let s = ExpirySpec {
        expires_at: SystemTime::UNIX_EPOCH,
    };
    assert_eq!(s.spec_name(), "ExpirySpec");
    assert!(s.validate().is_ok());
}

#[test]
fn test_owner_spec() {
    assert_eq!(OwnerSpec {}.spec_name(), "OwnerSpec");
    assert!(OwnerSpec {}.validate().is_ok());
}

#[test]
fn test_is_current_state_missing_key() {
    let specs = vec![
        at("from", &["from"]),
        at("current-state", &["currentState"]),
    ];
    let (got, ev) = is_current_state(&MapContext::new(), &specs).unwrap();
    assert!(got == -1.0 && is_err(&ev));
}

#[test]
fn test_is_current_state() {
    let specs = vec![
        at("from", &["from"]),
        at("current-state", &["currentState"]),
    ];
    for (name, from, current, want) in [
        ("match", "pending", "pending", 1.0),
        ("mismatch", "pending", "accepted", -1.0),
    ] {
        let ctx = MapContext::new();
        ctx.set("from", Rc::new(from.to_string()));
        ctx.set("currentState", Rc::new(current.to_string()));
        assert_eq!(is_current_state(&ctx, &specs).unwrap().0, want, "{name}");
    }
}

#[test]
fn test_is_current_state_value_types() {
    let s = |x: &str| Rc::new(x.to_string()) as Rc<dyn Any>;
    let cases: Vec<(&str, Rc<dyn Any>, Rc<dyn Any>, f64, bool)> = vec![
        ("int64 = string", Rc::new(2i64), s("2"), 1.0, false),
        (
            "int = json.Number",
            Rc::new(2isize),
            Rc::new(json("2")),
            1.0,
            false,
        ),
        ("string = string", s("pending"), s("pending"), 1.0, false),
        (
            "int64 != other int",
            Rc::new(2i64),
            Rc::new(3isize),
            -1.0,
            false,
        ),
        ("empty both", s(""), s(""), -1.0, false),
        ("nil both", nil(), nil(), -1.0, false),
        ("bool from", Rc::new(false), s("false"), -1.0, true),
        ("bool current-state", s("true"), Rc::new(true), -1.0, true),
    ];
    for (name, from, current, want, want_err) in cases {
        let specs = vec![lit_rc("from", from), lit_rc("current-state", current)];
        check_rule(
            is_current_state,
            &MapContext::new(),
            &specs,
            want,
            want_err,
            name,
        );
    }
}

#[test]
fn test_is_expired_empty_specs() {
    let (got, ev) = is_expired(&MapContext::new(), &[]).unwrap();
    assert!(got == -1.0 && is_err(&ev));
}

#[test]
fn test_is_expired() {
    let now = SystemTime::now();
    let hour = Duration::from_secs(3600);
    for (name, exp, want) in [
        ("expired", now - hour, 1.0),
        ("not expired", now + hour, -1.0),
    ] {
        let specs: Vec<Rc<dyn Spec>> = vec![Rc::new(ExpirySpec { expires_at: exp })];
        assert_eq!(
            is_expired(&MapContext::new(), &specs).unwrap().0,
            want,
            "{name}"
        );
    }
}

#[test]
fn test_is_owner_id_types() {
    let s = |x: &str| Rc::new(x.to_string()) as Rc<dyn Any>;
    let i = |x: i64| Rc::new(x) as Rc<dyn Any>;
    let n = |x: &str| Rc::new(json(x)) as Rc<dyn Any>;
    let cases: Vec<(&str, Rc<dyn Any>, Rc<dyn Any>, f64, bool)> = vec![
        ("int64 = int64", i(5), i(5), 1.0, false),
        ("int64 = string", i(5), s("5"), 1.0, false),
        ("string = int64", s("5"), i(5), 1.0, false),
        ("int64 = json.Number", i(5), n("5"), 1.0, false),
        ("json.Number = string", n("5"), s("5"), 1.0, false),
        ("int = int64", Rc::new(5isize), i(5), 1.0, false),
        ("int = string", Rc::new(5isize), s("5"), 1.0, false),
        ("int = json.Number", Rc::new(5isize), n("5"), 1.0, false),
        (
            "big int64 = string",
            i(9007199254740993),
            s("9007199254740993"),
            1.0,
            false,
        ),
        (
            "big int64 != neighbour json.Number",
            i(9007199254740993),
            n("9007199254740992"),
            -1.0,
            false,
        ),
        ("int64 != other int64", i(5), i(6), -1.0, false),
        ("int64 != other string", i(5), s("6"), -1.0, false),
        (
            "int != other json.Number",
            Rc::new(5isize),
            n("6"),
            -1.0,
            false,
        ),
        ("leading zero is not 5", i(5), s("05"), -1.0, false),
        ("decimal text is not 5", i(5), s("5.0"), -1.0, false),
        ("exponent text is not 5", i(5), n("5e0"), -1.0, false),
        ("nil both", nil(), nil(), -1.0, false),
        ("empty both", s(""), s(""), -1.0, false),
        ("nil vs 0", nil(), i(0), -1.0, false),
        ("bool id", Rc::new(true), s("true"), -1.0, true),
        ("bool owner", s("true"), Rc::new(true), -1.0, true),
    ];
    for (name, id, owner, want, want_err) in cases {
        let specs = vec![lit_rc("user-id", id), lit_rc("resource-owner-id", owner)];
        check_rule(is_owner, &MapContext::new(), &specs, want, want_err, name);
    }
}

#[test]
fn test_is_owner_missing_key() {
    let specs = vec![
        at("user-id", &["userID"]),
        at("resource-owner-id", &["resourceOwnerID"]),
    ];
    let (got, ev) = is_owner(&MapContext::new(), &specs).unwrap();
    assert!(got == -1.0 && is_err(&ev));
}

#[test]
fn test_is_owner() {
    let specs: Vec<Rc<dyn Spec>> = vec![
        Rc::new(OwnerSpec {}),
        at("user-id", &["userID"]),
        at("resource-owner-id", &["resourceOwnerID"]),
    ];
    for (name, uid, oid, want) in [("owner", "u1", "u1", 1.0), ("not owner", "u1", "u2", -1.0)] {
        let ctx = MapContext::new();
        ctx.set("userID", Rc::new(uid.to_string()));
        ctx.set("resourceOwnerID", Rc::new(oid.to_string()));
        assert_eq!(is_owner(&ctx, &specs).unwrap().0, want, "{name}");
    }
}

#[test]
fn test_machine_add() {
    let mut m = new_machine();
    let g = Graph::new("test:add");
    m.add("pending", "accept", "accepted", &g);
    let tr = m
        .transitions
        .get("pending:accept")
        .expect("registered under pending:accept");
    assert!(tr.from == "pending" && tr.event == "accept" && tr.to == "accepted");
    // 같은 그래프인지(Go `tr.graph != g`): 등록 뒤 g에 더한 규칙이 판정에 보인다.
    assert_eq!(m.can(&req(), &tctx("pending")).unwrap(), -1.0);
    g.rule(is_auth).unwrap();
    assert_eq!(m.can(&req(), &tctx("pending")).unwrap(), 1.0);
    assert_eq!(m.order, vec!["pending:accept"]);

    let g2 = Graph::new("test:add2");
    m.add("pending", "reject", "rejected", &g2);
    assert_eq!(m.order, vec!["pending:accept", "pending:reject"]);
}

#[test]
fn test_machine_can_allowed() {
    let mut m = new_machine();
    m.add(
        "pending",
        "accept",
        "accepted",
        &current_state_graph("proposal:accept"),
    );
    assert!(m.can(&req(), &tctx("pending")).unwrap() > 0.0);
}

#[test]
fn test_machine_can_cycle_error() {
    let mut m = new_machine();
    m.add("pending", "accept", "accepted", &cyclic_graph());
    assert!(
        m.can(&req(), &tctx("pending")).is_err(),
        "expected error for circular defeat graph"
    );
}

#[test]
fn test_machine_can_empty_graph() {
    let mut m = new_machine();
    m.add(
        "pending",
        "accept",
        "accepted",
        &Graph::new("proposal:accept"),
    );
    assert_eq!(m.can(&req(), &tctx("pending")).unwrap(), -1.0);
}

#[test]
fn test_machine_can_expired_with_override() {
    let mut m = new_machine();
    let expires_at = SystemTime::now() - Duration::from_secs(3600);
    let g = Graph::new("proposal:accept");
    let current = g
        .rule(is_current_state)
        .and_then(|r| r.with_spec(in_path("from", "from")))
        .and_then(|r| r.with_spec(in_path("current-state", "currentState")))
        .unwrap();
    let expired = g
        .counter(is_expired)
        .and_then(|r| r.with_spec(ExpirySpec { expires_at }))
        .unwrap();
    let over = g.except(is_admin).unwrap();
    expired.attacks(&current).unwrap();
    over.attacks(&expired).unwrap();
    m.add("pending", "accept", "accepted", &g);
    let mut tc = tctx("pending");
    tc.resource = Rc::new(AnyMap::from([(
        "ExpiresAt".to_string(),
        Rc::new(expires_at) as Rc<dyn Any>,
    )]));
    let v = m.can(&req(), &tc).unwrap();
    assert!(v > 0.0, "admin override defeats expired, got {v}");
}

#[test]
fn test_machine_can_state_mismatch() {
    let mut m = new_machine();
    m.add(
        "pending",
        "accept",
        "accepted",
        &current_state_graph("proposal:accept"),
    );
    assert!(m.can(&req(), &tctx("accepted")).unwrap() <= 0.0);
}

#[test]
fn test_machine_can_trace_cycle_error() {
    let mut m = new_machine();
    m.add("pending", "accept", "accepted", &cyclic_graph());
    assert!(m.can_trace(&req(), &tctx("pending")).is_err());
}

#[test]
fn test_machine_can_trace_empty_graph() {
    let mut m = new_machine();
    m.add(
        "pending",
        "accept",
        "accepted",
        &Graph::new("proposal:accept"),
    );
    let r = m.can_trace(&req(), &tctx("pending")).unwrap();
    assert_eq!(r.verdict, -1.0);
    assert!(
        r.from == "pending" && r.to == "accepted" && r.event == "accept",
        "{r:?}"
    );
    assert!(r.trace.is_empty());
}

#[test]
fn test_machine_can_trace() {
    let mut m = new_machine();
    let g = current_state_graph("proposal:accept");
    g.rule(is_auth).unwrap();
    m.add("pending", "accept", "accepted", &g);
    let r = m.can_trace(&req(), &tctx("pending")).unwrap();
    assert!(r.verdict > 0.0);
    assert!(
        r.from == "pending" && r.to == "accepted" && r.event == "accept",
        "{r:?}"
    );
    assert!(!r.trace.is_empty());
}

#[test]
fn test_machine_can_trace_unregistered() {
    assert!(new_machine().can_trace(&req(), &tctx("pending")).is_err());
}

#[test]
fn test_machine_can_unregistered_transition() {
    assert!(new_machine().can(&req(), &tctx("pending")).is_err());
}

#[test]
fn test_new_machine() {
    let m = new_machine();
    assert!(m.transitions.is_empty() && m.order.is_empty());
}
