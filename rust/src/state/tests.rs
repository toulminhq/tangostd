use std::any::Any;
use std::error::Error;
use std::rc::Rc;
use std::time::{Duration, SystemTime};

use tangine::{Context, MapContext, Spec};

use super::scalar_arg::scalar_arg;
use super::scalar_form::scalar_form;
use super::*;
use crate::internal::testutil::{at, lit, lit_rc};
use crate::internal::{nil, AnyMap};

type RuleOut = Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>;
type RuleFn = fn(&dyn Context, &[Rc<dyn Spec>]) -> RuleOut;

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

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/state"))
        .unwrap();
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

fn json(s: &str) -> serde_json::Value {
    serde_json::from_str(s).unwrap()
}
