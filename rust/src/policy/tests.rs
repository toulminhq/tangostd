use std::any::Any;
use std::collections::HashMap;
use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, MapContext, Spec};

use super::build_policy_context::build_policy_context;
use super::is_nil_value::is_nil_value;
use super::same_ip::same_ip;
use super::scalar_arg::scalar_arg;
use super::scalar_form::scalar_form;
use super::*;
use crate::internal::testutil::{at, ctx_of, lit, lit_rc};
use crate::internal::{nil, AnyMap};

// Go guard·format 시험(test_guard_*, test_format_*)은 Guard, GuardDebug, formatTrace,
// formatVerdict를 옮기지 않아 옮기지 않았다.

type RuleOut = Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>;
type RuleFn = fn(&dyn Context, &[Rc<dyn Spec>]) -> RuleOut;

#[derive(Debug, Clone, Default)]
#[allow(dead_code)]
struct TestUser {
    id: String,
    role: String,
    email: String,
}

fn user(id: &str, role: &str) -> Rc<dyn Any> {
    Rc::new(TestUser {
        id: id.into(),
        role: role.into(),
        ..Default::default()
    })
}

struct MockLimiter {
    limited: HashMap<String, bool>,
}

impl RateLimiter for MockLimiter {
    fn is_limited(&self, key: &str) -> bool {
        self.limited.get(key).copied().unwrap_or(false)
    }
}

fn limiter(ips: &[&str]) -> Rc<dyn Any> {
    let l: Rc<dyn RateLimiter> = Rc::new(MockLimiter {
        limited: ips.iter().map(|s| (s.to_string(), true)).collect(),
    });
    Rc::new(l)
}

fn s(v: &str) -> Rc<dyn Any> {
    Rc::new(v.to_string())
}

fn strs(v: &[&str]) -> Vec<String> {
    v.iter().map(|s| s.to_string()).collect()
}

fn headers(items: &[(&str, &str)]) -> Rc<dyn Any> {
    Rc::new(
        items
            .iter()
            .map(|(k, v)| (k.to_string(), v.to_string()))
            .collect::<HashMap<String, String>>(),
    )
}

fn num(s: &str) -> serde_json::Number {
    serde_json::from_str(s).unwrap()
}

fn spec<T: Spec + 'static>(v: T) -> Rc<dyn Spec> {
    Rc::new(v)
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

fn verdict(f: RuleFn, ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> f64 {
    f(ctx, specs).unwrap().0
}

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/policy"))
        .unwrap();
}

#[test]
fn test_has_header_rule() {
    let ctx = ctx_of(vec![
        (
            "headers",
            headers(&[("X-Token", "secret"), ("X-Empty", "")]),
        ),
        ("bad", s("not-a-map")),
    ]);
    let hs = || at("headers", &["headers"]);
    let h = |name: &str| {
        spec(HeaderSpec {
            header: name.into(),
        })
    };
    let cases: Vec<(&str, Vec<Rc<dyn Spec>>, f64, bool)> = vec![
        ("HeaderSpec present", vec![hs(), h("X-Token")], 1.0, false),
        (
            "HeaderSpec empty value",
            vec![h("X-Empty"), hs()],
            -1.0,
            false,
        ),
        ("HeaderSpec absent", vec![hs(), h("X-Other")], -1.0, false),
        (
            "in header present",
            vec![hs(), lit("header", "X-Token".to_string())],
            1.0,
            false,
        ),
        (
            "in header absent",
            vec![hs(), lit("header", "X-Other".to_string())],
            -1.0,
            false,
        ),
        ("headers missing", vec![h("X-Token")], -1.0, false),
        ("header missing", vec![hs()], -1.0, true),
        (
            "headers wrong type",
            vec![h("X-Token"), at("headers", &["bad"])],
            -1.0,
            true,
        ),
    ];
    for (name, specs, want, want_err) in cases {
        check_rule(has_header, &ctx, &specs, want, want_err, name);
    }
}

#[test]
fn test_has_header_branches() {
    let hs = || at("headers", &["headers"]);
    let token = || {
        spec(HeaderSpec {
            header: "X-Internal-Token".into(),
        })
    };
    // no header name
    let ctx = ctx_of(vec![(
        "headers",
        headers(&[("X-Internal-Token", "secret")]),
    )]);
    check_rule(has_header, &ctx, &[hs()], -1.0, true, "no header name");
    // headers wrong type
    let ctx = ctx_of(vec![("headers", s("not-a-map"))]);
    assert_eq!(verdict(has_header, &ctx, &[hs(), token()]), -1.0);
    // headers missing
    let ctx = MapContext::new();
    assert_eq!(verdict(has_header, &ctx, &[hs(), token()]), -1.0);
}

#[test]
fn test_has_header() {
    let cases: Vec<(&str, Vec<(&str, &str)>, f64)> = vec![
        ("has token", vec![("X-Internal-Token", "secret")], 1.0),
        ("no token", vec![], -1.0),
        ("empty token", vec![("X-Internal-Token", "")], -1.0),
    ];
    for (name, hv, want) in cases {
        let ctx = ctx_of(vec![("headers", headers(&hv))]);
        let specs = vec![
            at("headers", &["headers"]),
            spec(HeaderSpec {
                header: "X-Internal-Token".into(),
            }),
        ];
        assert_eq!(verdict(has_header, &ctx, &specs), want, "{name}");
    }
}

#[test]
fn test_is_authenticated_rule() {
    let ctx = ctx_of(vec![("user", user("u1", "")), ("nobody", nil())]);
    let cases: Vec<(&str, Vec<Rc<dyn Spec>>, f64)> = vec![
        ("user from ctx path", vec![at("user", &["user"])], 1.0),
        ("user literal", vec![lit("user", "alice".to_string())], 1.0),
        ("user nil", vec![at("user", &["nobody"])], -1.0),
        ("user missing", vec![], -1.0),
    ];
    for (name, specs, want) in cases {
        check_rule(is_authenticated, &ctx, &specs, want, false, name);
    }
}

#[test]
fn test_is_authenticated() {
    for (name, u, want) in [
        ("authenticated", user("u1", ""), 1.0),
        ("not authenticated", nil(), -1.0),
    ] {
        let ctx = ctx_of(vec![("user", u)]);
        let got = verdict(is_authenticated, &ctx, &[at("user", &["user"])]);
        assert_eq!(got, want, "{name}");
    }
}

#[test]
fn test_is_authenticated_user_unset() {
    let ctx = MapContext::new();
    check_rule(
        is_authenticated,
        &ctx,
        &[at("user", &["user"])],
        -1.0,
        false,
        "unset",
    );
}

#[test]
fn test_is_in_role_rule() {
    let ctx = ctx_of(vec![("user", user("u1", "admin")), ("role", s("admin"))]);
    let u = || at("user", &["user"]);
    let ur = || at("user-role", &["role"]);
    let rs = |r: &str| spec(RoleSpec { role: r.into() });
    let role = |r: &str| lit("role", r.to_string());
    let cases: Vec<(&str, Vec<Rc<dyn Spec>>, f64, bool)> = vec![
        ("RoleSpec match", vec![u(), ur(), rs("admin")], 1.0, false),
        (
            "RoleSpec mismatch",
            vec![rs("editor"), u(), ur()],
            -1.0,
            false,
        ),
        (
            "RoleSpec wins over in role",
            vec![u(), ur(), role("editor"), rs("admin")],
            1.0,
            false,
        ),
        ("in role match", vec![u(), ur(), role("admin")], 1.0, false),
        (
            "in role mismatch",
            vec![u(), ur(), role("editor")],
            -1.0,
            false,
        ),
        ("no user", vec![ur(), rs("admin")], -1.0, false),
        ("user-role missing", vec![u(), rs("admin")], -1.0, true),
        ("role missing", vec![u(), ur()], -1.0, true),
        (
            "role wrong type",
            vec![u(), ur(), lit("role", true)],
            -1.0,
            true,
        ),
        (
            "role number vs name",
            vec![u(), ur(), lit("role", 1i64)],
            -1.0,
            false,
        ),
    ];
    for (name, specs, want, want_err) in cases {
        check_rule(is_in_role, &ctx, &specs, want, want_err, name);
    }
}

#[test]
fn test_is_in_role_empty_specs() {
    let ctx = ctx_of(vec![("user", user("", "admin")), ("role", s("admin"))]);
    let specs = vec![at("user", &["user"]), at("user-role", &["role"])];
    check_rule(is_in_role, &ctx, &specs, -1.0, true, "empty specs");
}

#[test]
fn test_is_in_role() {
    for (name, u, role, ctx_role, want) in [
        ("match", user("", "admin"), "admin", "admin", 1.0),
        ("mismatch", user("", "user"), "admin", "user", -1.0),
        ("nil user", nil(), "admin", "", -1.0),
    ] {
        let ctx = ctx_of(vec![("user", u), ("role", s(ctx_role))]);
        let specs = vec![
            at("user", &["user"]),
            at("user-role", &["role"]),
            spec(RoleSpec { role: role.into() }),
        ];
        assert_eq!(verdict(is_in_role, &ctx, &specs), want, "{name}");
    }
}

#[test]
fn test_is_in_role_value_types() {
    let ctx = MapContext::new();
    let u = || lit_rc("user", user("u1", ""));
    let cases: Vec<(&str, Rc<dyn Any>, Rc<dyn Any>, Option<RoleSpec>, f64)> = vec![
        ("int64 = string", Rc::new(2i64), s("2"), None, 1.0),
        (
            "int = json.Number",
            Rc::new(2isize),
            Rc::new(num("2")),
            None,
            1.0,
        ),
        (
            "int64 = RoleSpec",
            Rc::new(2i64),
            nil(),
            Some(RoleSpec { role: "2".into() }),
            1.0,
        ),
        ("string = string", s("admin"), s("admin"), None, 1.0),
        ("int64 != other string", Rc::new(2i64), s("3"), None, -1.0),
        ("name != number", s("admin"), Rc::new(1i64), None, -1.0),
        ("empty both", s(""), s(""), None, -1.0),
        (
            "empty RoleSpec",
            s(""),
            nil(),
            Some(RoleSpec::default()),
            -1.0,
        ),
        ("nil user-role", nil(), s("admin"), None, -1.0),
    ];
    for (name, have, want, rs, result) in cases {
        let mut specs = vec![u(), lit_rc("user-role", have)];
        match rs {
            Some(r) => specs.push(spec(r)),
            None => specs.push(lit_rc("role", want)),
        }
        check_rule(is_in_role, &ctx, &specs, result, false, name);
    }
}

#[test]
fn test_is_ip_in_list_rule() {
    let ctx = ctx_of(vec![
        ("clientIP", s("1.2.3.4")),
        ("badIP", Rc::new(12345i64)),
    ]);
    let ip = || at("client-ip", &["clientIP"]);
    let block = || {
        spec(IPListSpec {
            purpose: "blocklist".into(),
            list: strs(&["9.9.9.9", "1.2.3.4"]),
        })
    };
    let other = || {
        spec(IPListSpec {
            purpose: "whitelist".into(),
            list: strs(&["10.0.0.1"]),
        })
    };
    let cases: Vec<(&str, Vec<Rc<dyn Spec>>, f64, bool)> = vec![
        ("IPListSpec in list", vec![ip(), block()], 1.0, false),
        ("IPListSpec not in list", vec![other(), ip()], -1.0, false),
        (
            "in list in list",
            vec![ip(), lit("list", strs(&["1.2.3.4"]))],
            1.0,
            false,
        ),
        (
            "in list empty",
            vec![ip(), lit("list", Vec::<String>::new())],
            -1.0,
            false,
        ),
        ("list missing", vec![ip()], -1.0, true),
        ("client-ip missing", vec![block()], -1.0, true),
        (
            "client-ip wrong type",
            vec![block(), at("client-ip", &["badIP"])],
            -1.0,
            true,
        ),
    ];
    for (name, specs, want, want_err) in cases {
        check_rule(is_ip_in_list, &ctx, &specs, want, want_err, name);
    }
}

#[test]
fn test_is_ip_in_list_branches() {
    let ip = || at("client-ip", &["clientIP"]);
    let list = || {
        spec(IPListSpec {
            purpose: "blocklist".into(),
            list: strs(&["1.2.3.4"]),
        })
    };
    // no list
    let ctx = ctx_of(vec![("clientIP", s("1.2.3.4"))]);
    check_rule(is_ip_in_list, &ctx, &[ip()], -1.0, true, "no list");
    // clientIP wrong type
    let ctx = ctx_of(vec![("clientIP", Rc::new(12345i64))]);
    assert_eq!(verdict(is_ip_in_list, &ctx, &[ip(), list()]), -1.0);
    // clientIP unset
    let ctx = MapContext::new();
    assert_eq!(verdict(is_ip_in_list, &ctx, &[ip(), list()]), -1.0);
}

#[test]
fn test_is_ip_in_list() {
    let blocklist = IPListSpec {
        purpose: "blocklist".into(),
        list: strs(&["1.2.3.4"]),
    };
    let whitelist = IPListSpec {
        purpose: "whitelist".into(),
        list: strs(&["10.0.0.1"]),
    };
    for (name, ip, list, want) in [
        ("blocked", "1.2.3.4", &blocklist, 1.0),
        ("not blocked", "5.6.7.8", &blocklist, -1.0),
        ("whitelisted", "10.0.0.1", &whitelist, 1.0),
        ("not whitelisted", "5.6.7.8", &whitelist, -1.0),
    ] {
        let ctx = ctx_of(vec![("clientIP", s(ip))]);
        let specs = vec![at("client-ip", &["clientIP"]), spec(list.clone())];
        assert_eq!(verdict(is_ip_in_list, &ctx, &specs), want, "{name}");
    }
}

#[test]
fn test_is_owner_rule() {
    let ctx = ctx_of(vec![
        ("user", user("u1", "")),
        ("userID", s("u1")),
        ("resourceOwner", s("u1")),
        ("otherOwner", s("u2")),
    ]);
    let u = || at("user", &["user"]);
    let uid = || at("user-id", &["userID"]);
    let owner = || at("resource-owner", &["resourceOwner"]);
    let other = || at("resource-owner", &["otherOwner"]);
    let cases: Vec<(&str, Vec<Rc<dyn Spec>>, f64, bool)> = vec![
        (
            "owner",
            vec![spec(OwnerSpec {}), u(), uid(), owner()],
            1.0,
            false,
        ),
        ("not owner", vec![u(), uid(), other()], -1.0, false),
        ("no user", vec![uid(), owner()], -1.0, false),
        ("user-id missing", vec![u(), owner()], -1.0, true),
        ("resource-owner missing", vec![u(), uid()], -1.0, true),
    ];
    for (name, specs, want, want_err) in cases {
        check_rule(is_owner, &ctx, &specs, want, want_err, name);
    }
}

#[test]
fn test_is_owner_id_types() {
    let ctx = MapContext::new();
    let i = |v: i64| -> Rc<dyn Any> { Rc::new(v) };
    let n = |v: &str| -> Rc<dyn Any> { Rc::new(num(v)) };
    let int = |v: isize| -> Rc<dyn Any> { Rc::new(v) };
    let cases: Vec<(&str, Rc<dyn Any>, Rc<dyn Any>, f64, bool)> = vec![
        ("int64 = int64", i(5), i(5), 1.0, false),
        ("int64 = string", i(5), s("5"), 1.0, false),
        ("string = int64", s("5"), i(5), 1.0, false),
        ("int64 = json.Number", i(5), n("5"), 1.0, false),
        ("json.Number = string", n("5"), s("5"), 1.0, false),
        ("int = int64", int(5), i(5), 1.0, false),
        ("int = string", int(5), s("5"), 1.0, false),
        ("int = json.Number", int(5), n("5"), 1.0, false),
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
        ("int != other json.Number", int(5), n("6"), -1.0, false),
        ("string case differs", s("u1"), s("U1"), -1.0, false),
        ("leading zero is not 5", i(5), s("05"), -1.0, false),
        ("decimal text is not 5", i(5), s("5.0"), -1.0, false),
        ("exponent text is not 5", i(5), n("5e0"), -1.0, false),
        ("spaces are not trimmed", i(5), s(" 5"), -1.0, false),
        ("nil both", nil(), nil(), -1.0, false),
        ("empty both", s(""), s(""), -1.0, false),
        ("nil vs empty", nil(), s(""), -1.0, false),
        ("nil vs 0", nil(), i(0), -1.0, false),
        ("bool id", Rc::new(true), s("true"), -1.0, true),
        ("bool owner", s("true"), Rc::new(true), -1.0, true),
    ];
    for (name, id, owner, want, want_err) in cases {
        let specs = vec![
            lit_rc("user", user("5", "")),
            lit_rc("user-id", id),
            lit_rc("resource-owner", owner),
        ];
        check_rule(is_owner, &ctx, &specs, want, want_err, name);
    }
}

#[test]
fn test_is_owner() {
    let specs = vec![
        spec(OwnerSpec {}),
        at("user", &["user"]),
        at("user-id", &["userID"]),
        at("resource-owner", &["resourceOwner"]),
    ];
    for (name, u, uid, owner, want) in [
        ("owner", user("u1", ""), "u1", "u1", 1.0),
        ("not owner", user("u1", ""), "u1", "u2", -1.0),
        ("nil user", nil(), "", "u1", -1.0),
    ] {
        let ctx = ctx_of(vec![
            ("user", u),
            ("userID", s(uid)),
            ("resourceOwner", s(owner)),
        ]);
        assert_eq!(verdict(is_owner, &ctx, &specs), want, "{name}");
    }
}

#[test]
fn test_is_owner_user_unset() {
    let ctx = MapContext::new();
    let specs = vec![spec(OwnerSpec {}), at("user", &["user"])];
    check_rule(is_owner, &ctx, &specs, -1.0, false, "unset");
}

#[test]
fn test_is_rate_limited_rule() {
    let ctx = ctx_of(vec![
        ("rateLimiter", limiter(&["1.2.3.4"])),
        ("badLimiter", s("not-a-limiter")),
    ]);
    let l = || at("rate-limiter", &["rateLimiter"]);
    let ip = |v: &str| lit("client-ip", v.to_string());
    let cases: Vec<(&str, Vec<Rc<dyn Spec>>, f64, bool)> = vec![
        ("limited", vec![l(), ip("1.2.3.4")], 1.0, false),
        ("not limited", vec![l(), ip("5.6.7.8")], -1.0, false),
        ("limiter missing", vec![ip("1.2.3.4")], -1.0, false),
        (
            "limiter wrong type",
            vec![at("rate-limiter", &["badLimiter"])],
            -1.0,
            true,
        ),
        ("client-ip missing", vec![l()], -1.0, true),
    ];
    for (name, specs, want, want_err) in cases {
        check_rule(is_rate_limited, &ctx, &specs, want, want_err, name);
    }
}

#[test]
fn test_is_rate_limited_branches() {
    let specs = vec![
        at("rate-limiter", &["rateLimiter"]),
        at("client-ip", &["clientIP"]),
    ];
    // limiter wrong type
    let ctx = ctx_of(vec![
        ("clientIP", s("1.2.3.4")),
        ("rateLimiter", s("not-a-limiter")),
    ]);
    check_rule(
        is_rate_limited,
        &ctx,
        &specs,
        -1.0,
        true,
        "limiter wrong type",
    );
    // limiter unset
    let ctx = ctx_of(vec![("clientIP", s("1.2.3.4"))]);
    check_rule(is_rate_limited, &ctx, &specs, -1.0, false, "limiter unset");
    // clientIP wrong type
    let ctx = ctx_of(vec![
        ("rateLimiter", limiter(&["1.2.3.4"])),
        ("clientIP", Rc::new(12345i64)),
    ]);
    assert_eq!(verdict(is_rate_limited, &ctx, &specs), -1.0);
}

#[test]
fn test_is_rate_limited() {
    let specs = vec![
        at("rate-limiter", &["rateLimiter"]),
        at("client-ip", &["clientIP"]),
    ];
    for (name, ip, want) in [
        ("limited", "1.2.3.4", 1.0),
        ("not limited", "5.6.7.8", -1.0),
    ] {
        let ctx = ctx_of(vec![
            ("clientIP", s(ip)),
            ("rateLimiter", limiter(&["1.2.3.4"])),
        ]);
        assert_eq!(verdict(is_rate_limited, &ctx, &specs), want, "{name}");
    }
}

#[test]
fn test_same_ip() {
    for (a, b, want) in [
        ("10.0.0.1", "10.0.0.1", true),
        ("10.0.0.1", "::ffff:10.0.0.1", true),
        ("2001:DB8::1", "2001:db8::1", true),
        ("10.0.0.1", "10.0.0.2", false),
        ("", "", false),
        ("10.0.0.1", "", false),
        ("localhost", "localhost", true),
        ("localhost", "127.0.0.1", false),
    ] {
        assert_eq!(same_ip(a, b), want, "same_ip({a:?}, {b:?})");
    }
    let ctx = MapContext::new();
    let block = spec(IPListSpec {
        purpose: "block".into(),
        list: strs(&["10.0.0.1"]),
    });
    let v = verdict(
        is_ip_in_list,
        &ctx,
        &[block, lit("client-ip", "::ffff:10.0.0.1".to_string())],
    );
    assert_eq!(v, 1.0, "mapped spelling escaped the block list");
    let v = verdict(
        is_ip_in_list,
        &ctx,
        &[lit("list", strs(&[""])), lit("client-ip", String::new())],
    );
    assert_eq!(v, -1.0, "empty client-ip matched an empty entry");
}

#[test]
fn test_scalar_arg() {
    let id = |v: Rc<dyn Any>| vec![lit_rc("id", v)];
    let cases: Vec<(&str, Vec<Rc<dyn Spec>>, &str, bool)> = vec![
        ("missing", vec![], "", true),
        ("nil", id(nil()), "", false),
        ("not scalar", id(Rc::new(strs(&["a"]))), "", true),
        ("string", id(s("u1")), "u1", false),
        ("int64", id(Rc::new(5i64)), "5", false),
        ("json.Number", id(Rc::new(num("5"))), "5", false),
    ];
    for (name, specs, want, want_err) in cases {
        let got = scalar_arg(&MapContext::new(), &specs, "id");
        assert_eq!(got.is_err(), want_err, "{name}");
        assert_eq!(got.unwrap_or_default(), want, "{name}");
    }
}

#[test]
fn test_scalar_form() {
    // Go의 이름 붙은 형(role string, userID int64)과 uintptr은 Rust에 해당이 없어 뺐다.
    let cases: Vec<(Rc<dyn Any>, Option<&str>)> = vec![
        (s("u1"), Some("u1")),
        (s(""), Some("")),
        (Rc::new(num("42")), Some("42")),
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
        (Rc::new(strs(&["5"])), None),
        (Rc::new(()), None),
        (Rc::new(Box::new(0i64)), None),
    ];
    for (i, (v, want)) in cases.into_iter().enumerate() {
        assert_eq!(scalar_form(v.as_ref()).as_deref(), want, "case {i}");
    }
}

#[test]
fn test_build_policy_context() {
    let rc = RequestContext {
        user: s("alice"),
        client_ip: "127.0.0.1".into(),
        resource_owner_id: "owner-1".into(),
        headers: HashMap::from([("X-Test".to_string(), "1".to_string())]),
        rate_limiter: None,
        metadata: AnyMap::from([("k".to_string(), s("v"))]),
        role: "admin".into(),
        user_id: "u-1".into(),
        resource_owner: "u-1".into(),
        ip_blocked: true,
    };
    let ctx = build_policy_context(&rc);
    let get = |k: &str| ctx.get(k).unwrap_or_else(|| panic!("key {k:?} not set"));
    let str_of = |k: &str| get(k).downcast_ref::<String>().cloned();
    assert!(Rc::ptr_eq(&get("user"), &rc.user));
    assert_eq!(str_of("clientIP").as_deref(), Some("127.0.0.1"));
    assert_eq!(str_of("resourceOwnerID").as_deref(), Some("owner-1"));
    let h = get("headers");
    let h = h.downcast_ref::<HashMap<String, String>>().unwrap();
    assert_eq!(h.get("X-Test").map(String::as_str), Some("1"));
    assert!(is_nil_value(get("rateLimiter").as_ref()));
    assert_eq!(str_of("role").as_deref(), Some("admin"));
    assert_eq!(str_of("userID").as_deref(), Some("u-1"));
    assert_eq!(str_of("resourceOwner").as_deref(), Some("u-1"));
    assert_eq!(get("ipBlocked").downcast_ref::<bool>(), Some(&true));
    let md = get("metadata");
    let m = md.downcast_ref::<AnyMap>().unwrap();
    assert_eq!(
        m["k"].downcast_ref::<String>().map(String::as_str),
        Some("v")
    );

    // 제한기가 있으면 `Rc<dyn RateLimiter>`로 들어간다(Go 시험 밖, 같은 키의 다른 갈래).
    let l: Rc<dyn RateLimiter> = Rc::new(MockLimiter {
        limited: HashMap::from([("1.2.3.4".to_string(), true)]),
    });
    let rc = RequestContext {
        rate_limiter: Some(l),
        ..rc
    };
    let ctx = build_policy_context(&rc);
    let v = ctx.get("rateLimiter").unwrap();
    assert!(v
        .downcast_ref::<Rc<dyn RateLimiter>>()
        .unwrap()
        .is_limited("1.2.3.4"));
}

#[test]
fn test_spec_names_and_validate() {
    assert_eq!(HeaderSpec::default().spec_name(), "HeaderSpec");
    assert_eq!(IPListSpec::default().spec_name(), "IPListSpec");
    assert_eq!(OwnerSpec {}.spec_name(), "OwnerSpec");
    assert_eq!(RoleSpec::default().spec_name(), "RoleSpec");

    let err = |r: Result<(), Box<dyn Error>>| r.err().map(|e| e.to_string());
    assert_eq!(
        err(HeaderSpec::default().validate()).as_deref(),
        Some("HeaderSpec: header is required")
    );
    assert!(HeaderSpec {
        header: "X-Token".into()
    }
    .validate()
    .is_ok());
    assert_eq!(
        err(IPListSpec::default().validate()).as_deref(),
        Some("IPListSpec: Purpose is required")
    );
    assert!(IPListSpec {
        purpose: "blocklist".into(),
        list: vec![]
    }
    .validate()
    .is_ok());
    assert!(OwnerSpec {}.validate().is_ok());
    assert_eq!(
        err(RoleSpec::default().validate()).as_deref(),
        Some("RoleSpec: Role is required")
    );
    assert!(RoleSpec {
        role: "admin".into()
    }
    .validate()
    .is_ok());
}

#[test]
fn test_typed_nil_user() {
    // Rust에는 형 있는 nil 포인터·map이 없다. Go의 `(*nilUserClaims)(nil)`, nil map 자리에
    // nil `()`와 그것을 한 겹 더 싼 `Rc<dyn Any>`를 쓴다.
    let wrapped: Rc<dyn Any> = Rc::new(nil());
    for u in [nil(), wrapped] {
        let ctx = MapContext::new();
        let v = verdict(is_authenticated, &ctx, &[lit_rc("user", u.clone())]);
        assert_eq!(v, -1.0, "is_authenticated(nil)");
        let specs = vec![
            lit_rc("user", u.clone()),
            lit("user-role", "admin".to_string()),
            lit("role", "admin".to_string()),
        ];
        assert_eq!(verdict(is_in_role, &ctx, &specs), -1.0, "is_in_role(nil)");
        let specs = vec![
            lit_rc("user", u),
            lit("user-id", "1".to_string()),
            lit("resource-owner", "1".to_string()),
        ];
        assert_eq!(verdict(is_owner, &ctx, &specs), -1.0, "is_owner(nil)");
    }
    let ctx = MapContext::new();
    let real = user("1", "");
    let v = verdict(is_authenticated, &ctx, &[lit_rc("user", real.clone())]);
    assert_eq!(v, 1.0, "is_authenticated(real)");
    let specs = vec![
        lit_rc("user", real),
        lit("user-id", "1".to_string()),
        lit("resource-owner", "1".to_string()),
    ];
    assert_eq!(verdict(is_owner, &ctx, &specs), 1.0, "is_owner(real)");
    assert!(is_nil_value(nil().as_ref()) && !is_nil_value(&0i64));
}
