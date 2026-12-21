use std::any::Any;
use std::collections::HashMap;
use std::error::Error;
use std::rc::Rc;

use tangine::{CtxRef, Fact, MapContext, Spec, StringListSpec};

use super::compare::compare;
use super::compare_numeric::compare_numeric;
use super::contains_equal::contains_equal;
use super::contains_string::contains_string;
use super::decide::decide;
use super::in_comma_list::in_comma_list;
use super::is_empty_value::is_empty_value;
use super::is_member::is_member;
use super::is_nil::is_nil;
use super::judge::judge;
use super::numbers::numbers;
use super::numeric_op::numeric_op;
use super::*;
use crate::internal::testutil::{at, ctx_of, lit, lit_rc};
use crate::internal::{fmt_v, AnyList, AnyMap};

type Rule = fn(
    &dyn tangine::Context,
    &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>;

fn rc(v: impl Any) -> Rc<dyn Any> {
    Rc::new(v)
}

fn s(v: &str) -> Rc<dyn Any> {
    Rc::new(v.to_string())
}

fn nil() -> Rc<dyn Any> {
    Rc::new(())
}

fn strs(items: &[&str]) -> Vec<String> {
    items.iter().map(|x| x.to_string()).collect()
}

fn list_spec(items: &[&str]) -> StringListSpec {
    StringListSpec::new("grades", &strs(items))
}

/// `InSpec{Name, Value: CtxRef{Path}}`.
fn rf(name: &str, path: &[&str]) -> Rc<dyn Spec> {
    lit(name, CtxRef { path: strs(path) })
}

fn ls(name: &str, v: &str) -> Rc<dyn Spec> {
    lit(name, v.to_string())
}

/// Go 시험들이 공통으로 쓰는 ctx: score, grade, flag, blank, grades.
fn base_ctx() -> MapContext {
    ctx_of(vec![
        ("score", rc(700i64)),
        ("grade", s("VIP")),
        ("flag", rc(true)),
        ("blank", s("")),
        ("grades", rc(list_spec(&["VIP"]))),
    ])
}

/// rule을 돌려 판정과 증거가 `Fact`인지를 본다.
fn run(rule: Rule, ctx: &MapContext, specs: &[Rc<dyn Spec>]) -> (f64, Option<Fact>) {
    let (v, ev) = rule(ctx, specs).expect("expression rules never fail");
    let fact = ev.and_then(|e| e.downcast_ref::<Fact>().cloned());
    (v, fact)
}

fn check_table(
    label: &str,
    rule: Rule,
    ctx: &MapContext,
    cases: Vec<(&str, Vec<Rc<dyn Spec>>, f64)>,
) {
    for (name, specs, want) in cases {
        let (v, fact) = run(rule, ctx, &specs);
        assert!(
            v == want && fact.is_some(),
            "{label} {name}: got {v}, fact {}; want {want}",
            fact.is_some()
        );
    }
}

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/expression"))
        .unwrap();
}

#[test]
fn test_compare() {
    let cases: Vec<(&str, &str, Rc<dyn Any>, bool, Rc<dyn Any>, bool)> = vec![
        ("is empty: no value", "is empty", nil(), false, nil(), true),
        ("is empty: value", "is empty", s("a"), true, nil(), false),
        (
            "is not empty: value",
            "is not empty",
            s("a"),
            true,
            nil(),
            true,
        ),
        (
            "is not empty: no value",
            "is not empty",
            s("a"),
            false,
            nil(),
            false,
        ),
        ("equals: same", "equals", rc(2i64), true, s("2"), true),
        ("equals: nil rhs", "equals", s("a"), true, nil(), false),
        (
            "equals ignoring case: same",
            "equals ignoring case",
            s("ABC"),
            true,
            s("abc"),
            true,
        ),
        (
            "equals ignoring case: different",
            "equals ignoring case",
            s("ABC"),
            true,
            s("abd"),
            false,
        ),
        ("is in: member", "is in", s("b"), true, s("a, b"), true),
        ("is in: not member", "is in", s("c"), true, s("a, b"), false),
        (
            "is greater than",
            "is greater than",
            rc(3i64),
            true,
            rc(2i64),
            true,
        ),
        (
            "is less than: no value",
            "is less than",
            rc(1i64),
            false,
            rc(2i64),
            false,
        ),
        ("is at most", "is at most", rc(2i64), true, rc(2i64), true),
        (
            "is at least",
            "is at least",
            rc(1i64),
            true,
            rc(2i64),
            false,
        ),
        (
            "unknown operator",
            "is between",
            rc(1i64),
            true,
            rc(1i64),
            false,
        ),
    ];
    for (name, op, lhs, ok, rhs, want) in cases {
        assert_eq!(compare(op, lhs.as_ref(), ok, rhs.as_ref()), want, "{name}");
    }
}

#[test]
fn test_compare_numeric() {
    let cases: Vec<(&str, &str, Rc<dyn Any>, Rc<dyn Any>, bool)> = vec![
        ("not a number", "is at least", s("x"), rc(1i64), false),
        ("NaN", "is at most", s("NaN"), rc(1i64), false),
        ("greater", "is greater than", rc(3i64), s("2"), true),
        ("not less", "is less than", rc(3.5f64), rc(2i64), false),
    ];
    for (name, op, lhs, rhs, want) in cases {
        assert_eq!(
            compare_numeric(op, lhs.as_ref(), rhs.as_ref()),
            want,
            "{name}"
        );
    }
}

#[test]
fn test_contains_equal() {
    let cases: Vec<(&str, Rc<dyn Any>, AnyList, bool)> = vec![
        ("match by %v form", s("2"), vec![rc(1i64), rc(2i64)], true),
        ("no match", s("3"), vec![rc(1i64), rc(2i64)], false),
        ("empty list", s("1"), vec![], false),
        ("nil element", s("<nil>"), vec![nil()], false),
    ];
    for (name, lhs, items, want) in cases {
        assert_eq!(contains_equal(lhs.as_ref(), &items), want, "{name}");
    }
}

#[test]
fn test_contains_string() {
    assert!(contains_string(&strs(&["a", "b"]), "b"), "match");
    assert!(!contains_string(&strs(&["a", "b"]), "B"), "case differs");
    assert!(!contains_string(&[], "a"), "empty list");
}

#[test]
fn test_decide() {
    let cases: Vec<(
        &str,
        &str,
        Rc<dyn Any>,
        bool,
        Rc<dyn Any>,
        bool,
        bool,
        f64,
        &str,
        Option<&str>,
    )> = vec![
        (
            "true with rhs",
            "equals",
            s("a"),
            true,
            s("a"),
            true,
            false,
            1.0,
            "equals a",
            Some("a"),
        ),
        (
            "false with rhs",
            "equals",
            s("a"),
            true,
            s("b"),
            true,
            false,
            -1.0,
            "equals b",
            Some("a"),
        ),
        (
            "no value, no rhs",
            "is empty",
            s("ignored"),
            false,
            nil(),
            false,
            false,
            1.0,
            "is empty",
            None,
        ),
        (
            "negated",
            "is empty",
            s("ignored"),
            false,
            nil(),
            false,
            true,
            -1.0,
            "is empty",
            None,
        ),
    ];
    for (name, op, lhs, ok, rhs, has_rhs, negate, want, expected, actual) in cases {
        let (got, ev) = decide(op, &lhs, ok, &rhs, has_rhs, negate);
        assert_eq!(got, want, "{name}: verdict");
        let fact = ev
            .and_then(|e| e.downcast_ref::<Fact>().cloned())
            .expect("Fact");
        assert_eq!(fmt_v(fact.r#where.as_ref()), "value", "{name}: where");
        assert_eq!(fmt_v(fact.expected.as_ref()), expected, "{name}: expected");
        match actual {
            Some(a) => assert_eq!(
                fact.actual.downcast_ref::<String>().map(String::as_str),
                Some(a),
                "{name}: actual"
            ),
            None => assert!(fact.actual.is::<()>(), "{name}: actual want nil"),
        }
    }
}

#[test]
fn test_in_comma_list() {
    assert!(in_comma_list("b", "a, b ,c"), "trimmed match");
    assert!(!in_comma_list("d", "a,b,c"), "no match");
    assert!(!in_comma_list("", ""), "empty lhs, empty rhs");
    assert!(!in_comma_list("", "a,,b"), "empty lhs, empty item");
}

// Go의 형 있는 nil(nil 포인터·맵·슬라이스·함수·채널) 경우는 Rust에 그런 값이 없어 옮기지 않았다.
#[test]
fn test_is_nil() {
    let one: Rc<dyn Any> = rc(1i64);
    let cases: Vec<(&str, Rc<dyn Any>, bool)> = vec![
        ("untyped nil", nil(), true),
        ("wrapped nil", rc(nil()), true),
        ("pointer", rc(one), false),
        ("empty slice", rc(Vec::<i64>::new()), false),
        ("int", rc(0i64), false),
        ("string", s(""), false),
    ];
    for (name, v, want) in cases {
        assert_eq!(is_nil(v.as_ref()), want, "{name}");
    }
}

#[test]
fn test_is_empty_value() {
    let cases: Vec<(&str, Rc<dyn Any>, bool)> = vec![
        ("nil", nil(), true),
        ("empty slice", rc(AnyList::new()), true),
        ("slice", rc(strs(&["a"])), false),
        ("empty map", rc(HashMap::<String, i64>::new()), true),
        ("map", rc(HashMap::from([("a".to_string(), 1i64)])), false),
        ("empty string", s(""), true),
        ("string", s("a"), false),
        ("zero number", rc(0i64), false),
    ];
    for (name, v, want) in cases {
        assert_eq!(is_empty_value(v.as_ref()), want, "{name}");
    }
}

#[test]
fn test_is_member() {
    let cases: Vec<(&str, Rc<dyn Any>, bool, Rc<dyn Any>, bool)> = vec![
        ("no value", s("a"), false, s("a"), false),
        ("nil lhs", nil(), true, s("a"), false),
        (
            "StringList",
            s("b"),
            true,
            rc(StringListSpec::new("roles", &strs(&["a", "b"]))),
            true,
        ),
        ("[]string", rc(2i64), true, rc(strs(&["1", "2"])), true),
        ("[]string miss", s("c"), true, rc(strs(&["a", "b"])), false),
        ("[]any", s("2"), true, rc(vec![rc(2i64)] as AnyList), true),
        ("comma list", s("b"), true, s("a, b"), true),
        ("comma list miss", s("c"), true, s("a, b"), false),
    ];
    for (name, lhs, ok, rhs, want) in cases {
        assert_eq!(is_member(lhs.as_ref(), ok, rhs.as_ref()), want, "{name}");
    }
}

#[test]
fn test_numbers() {
    let cases: Vec<(&str, Rc<dyn Any>, Rc<dyn Any>, Option<(f64, f64)>)> = vec![
        ("both parse", rc(2i64), s("3.5"), Some((2.0, 3.5))),
        ("lhs not a number", s("x"), rc(1i64), None),
        ("rhs not a number", rc(1i64), s("y"), None),
        ("lhs NaN", rc(f64::NAN), rc(1i64), None),
        ("rhs NaN", rc(1i64), s("NaN"), None),
        ("lhs Inf", rc(f64::INFINITY), rc(1i64), None),
        ("rhs -Inf", rc(1i64), s("-Inf"), None),
    ];
    for (name, lhs, rhs, want) in cases {
        assert_eq!(numbers(lhs.as_ref(), rhs.as_ref()), want, "{name}");
    }
}

#[test]
fn test_numeric_op() {
    for (op, fv, tv, want) in [
        ("is greater than", 2.0, 1.0, true),
        ("is greater than", 1.0, 1.0, false),
        ("is less than", 1.0, 2.0, true),
        ("is less than", 2.0, 2.0, false),
        ("is at most", 2.0, 2.0, true),
        ("is at most", 3.0, 2.0, false),
        ("is at least", 2.0, 2.0, true),
        ("is at least", 1.0, 2.0, false),
    ] {
        assert_eq!(numeric_op(op, fv, tv), want, "{op} {fv} {tv}");
    }
}

#[test]
fn test_judge() {
    let ctx = MapContext::new();
    let cases: Vec<(&str, Vec<Rc<dyn Spec>>, &str, &str, bool, f64)> = vec![
        (
            "rhs equals",
            vec![ls("value", "a"), ls("target", "a")],
            "equals",
            "target",
            false,
            1.0,
        ),
        (
            "rhs missing",
            vec![ls("value", "a")],
            "equals",
            "target",
            false,
            -1.0,
        ),
        ("no rhs, missing value", vec![], "is empty", "", false, 1.0),
        (
            "no rhs, negated",
            vec![ls("value", "a")],
            "is empty",
            "",
            true,
            1.0,
        ),
    ];
    for (name, specs, op, rhs_name, negate, want) in cases {
        assert_eq!(judge(&ctx, &specs, op, rhs_name, negate).0, want, "{name}");
    }
}

/// is_empty·is_not_empty 표(Go TestIsEmpty). 판정은 is_empty 기준.
fn empty_cases() -> Vec<(&'static str, Vec<Rc<dyn Spec>>, f64)> {
    vec![
        ("holds: empty string", vec![ls("value", "")], 1.0),
        ("fails: text", vec![ls("value", "x")], -1.0),
        ("holds: nil", vec![lit("value", ())], 1.0),
        (
            "boundary: zero is not empty",
            vec![lit("value", 0i64)],
            -1.0,
        ),
        ("boundary: space is not empty", vec![ls("value", " ")], -1.0),
        ("missing value", vec![], 1.0),
        ("absent ctx path", vec![at("value", &["nope"])], 1.0),
        (
            "type mismatch: false is not empty",
            vec![lit("value", false)],
            -1.0,
        ),
        ("ctx path", vec![at("value", &["grade"])], -1.0),
        ("ctx ref absent", vec![rf("value", &["nope"])], 1.0),
        ("ctx ref empty", vec![rf("value", &["blank"])], 1.0),
    ]
}

fn negate(
    cases: Vec<(&'static str, Vec<Rc<dyn Spec>>, f64)>,
) -> Vec<(&'static str, Vec<Rc<dyn Spec>>, f64)> {
    cases.into_iter().map(|(n, s, w)| (n, s, -w)).collect()
}

#[test]
fn test_is_empty() {
    check_table("IsEmpty", is_empty, &base_ctx(), empty_cases());
}

#[test]
fn test_is_not_empty() {
    check_table(
        "IsNotEmpty",
        is_not_empty,
        &base_ctx(),
        negate(empty_cases()),
    );
}

/// equals·not_equals 표(Go TestEquals). 판정은 equals 기준.
fn equals_cases() -> Vec<(&'static str, Vec<Rc<dyn Spec>>, f64)> {
    vec![
        ("holds", vec![ls("value", "VIP"), ls("target", "VIP")], 1.0),
        (
            "fails",
            vec![ls("value", "VIP"), ls("target", "GOLD")],
            -1.0,
        ),
        (
            "boundary: case sensitive",
            vec![ls("value", "vip"), ls("target", "VIP")],
            -1.0,
        ),
        (
            "boundary: empty strings",
            vec![ls("value", ""), ls("target", "")],
            1.0,
        ),
        ("missing value", vec![ls("target", "VIP")], -1.0),
        (
            "absent ctx path",
            vec![at("value", &["nope"]), ls("target", "VIP")],
            -1.0,
        ),
        (
            "nil equals nothing, not even a missing target",
            vec![lit("value", ())],
            -1.0,
        ),
        (
            "type mismatch: int64 vs string",
            vec![lit("value", 5i64), ls("target", "5")],
            1.0,
        ),
        (
            "type mismatch: bool vs string",
            vec![lit("value", true), ls("target", "true")],
            1.0,
        ),
        (
            "type mismatch: float vs int",
            vec![lit("value", 5.0f64), lit("target", 5i64)],
            1.0,
        ),
        (
            "ctx path",
            vec![at("value", &["grade"]), ls("target", "VIP")],
            1.0,
        ),
        (
            "ctx ref both sides",
            vec![rf("value", &["grade"]), rf("target", &["grade"])],
            1.0,
        ),
    ]
}

#[test]
fn test_equals() {
    check_table("Equals", equals, &base_ctx(), equals_cases());
}

#[test]
fn test_not_equals() {
    check_table("NotEquals", not_equals, &base_ctx(), negate(equals_cases()));
}

#[test]
fn test_equals_ignore_case() {
    let ctx = ctx_of(vec![("email", s("Person@Gmail.com"))]);
    let cases = vec![
        (
            "same case",
            vec![ls("value", "a@b.c"), ls("target", "a@b.c")],
            1.0,
        ),
        (
            "different case",
            vec![ls("value", "A@B.C"), ls("target", "a@b.c")],
            1.0,
        ),
        (
            "unicode fold",
            vec![ls("value", "ΣΑΣ"), ls("target", "σας")],
            1.0,
        ),
        (
            "different text",
            vec![ls("value", "a@b.c"), ls("target", "x@b.c")],
            -1.0,
        ),
        (
            "whitespace not trimmed",
            vec![ls("value", " a@b.c"), ls("target", "a@b.c")],
            -1.0,
        ),
        (
            "empty strings",
            vec![ls("value", ""), ls("target", "")],
            1.0,
        ),
        ("missing value", vec![ls("target", "a")], -1.0),
        (
            "nil equals nothing, not even a missing target",
            vec![lit("value", ())],
            -1.0,
        ),
        (
            "type mismatch: bool vs string",
            vec![lit("value", true), ls("target", "TRUE")],
            1.0,
        ),
        (
            "ctx path",
            vec![at("value", &["email"]), ls("target", "person@gmail.com")],
            1.0,
        ),
    ];
    for (name, specs, want) in cases {
        let (v, fact) = run(equals_ignore_case, &ctx, &specs);
        let fact = fact.expect("Fact");
        assert!(
            v == want && fmt_v(fact.r#where.as_ref()) == "value",
            "{name}: got {v}; want {want}"
        );
    }
}

#[test]
fn test_not_equals_ignore_case() {
    let ctx = MapContext::new();
    let cases = vec![
        (
            "different case is equal",
            vec![ls("value", "A@B.C"), ls("target", "a@b.c")],
            "a@b.c",
            -1.0,
        ),
        (
            "different text",
            vec![ls("value", "a@b.c"), ls("target", "x@b.c")],
            "x@b.c",
            1.0,
        ),
        ("missing value", vec![ls("target", "a")], "a", 1.0),
    ];
    for (name, specs, target, want) in cases {
        let (v, fact) = run(not_equals_ignore_case, &ctx, &specs);
        let fact = fact.expect("Fact");
        assert_eq!(v, want, "{name}");
        assert_eq!(
            fmt_v(fact.expected.as_ref()),
            format!("equals ignoring case {target}"),
            "{name}"
        );
    }
}

/// is_in·is_not_in 표(Go TestIsIn). 판정은 is_in 기준.
fn in_cases() -> Vec<(&'static str, Vec<Rc<dyn Spec>>, f64)> {
    let spec = || lit("list", list_spec(&["VIP", "a,b", " GOLD"]));
    vec![
        (
            "holds: comma list",
            vec![ls("value", "GOLD"), ls("list", "VIP, GOLD")],
            1.0,
        ),
        (
            "fails: comma list",
            vec![ls("value", "SILVER"), ls("list", "VIP, GOLD")],
            -1.0,
        ),
        (
            "boundary: comma list trims spaces",
            vec![ls("value", "GOLD"), ls("list", " VIP ,  GOLD ")],
            1.0,
        ),
        (
            "holds: list spec exact",
            vec![ls("value", "a,b"), spec()],
            1.0,
        ),
        (
            "boundary: list spec does not split",
            vec![ls("value", "a"), spec()],
            -1.0,
        ),
        (
            "boundary: list spec does not trim",
            vec![ls("value", "GOLD"), spec()],
            -1.0,
        ),
        (
            "boundary: list spec case sensitive",
            vec![ls("value", "vip"), spec()],
            -1.0,
        ),
        ("missing value", vec![ls("list", "VIP")], -1.0),
        (
            "absent ctx path",
            vec![at("value", &["nope"]), ls("list", "VIP")],
            -1.0,
        ),
        ("missing list", vec![ls("value", "VIP")], -1.0),
        (
            "type mismatch: int64 in string list",
            vec![lit("value", 2i64), ls("list", "1, 2, 3")],
            1.0,
        ),
        ("ctx path", vec![at("value", &["grade"]), spec()], 1.0),
        (
            "ctx ref list",
            vec![ls("value", "VIP"), rf("list", &["grades"])],
            1.0,
        ),
    ]
}

#[test]
fn test_is_in() {
    check_table("IsIn", is_in, &base_ctx(), in_cases());
}

#[test]
fn test_is_not_in() {
    check_table("IsNotIn", is_not_in, &base_ctx(), negate(in_cases()));
}

#[test]
fn test_is_in_array() {
    let ctx = ctx_of(vec![
        ("grade", s("GOLD")),
        ("allowed", rc(vec![s("VIP"), s("GOLD")] as AnyList)),
    ]);
    let arr = |items: Vec<Rc<dyn Any>>| lit("list", items as AnyList);
    let json_two: Rc<dyn Any> = rc(serde_json::json!(2));
    let cases: Vec<(&str, Vec<Rc<dyn Spec>>, f64)> = vec![
        (
            "[]any holds",
            vec![ls("value", "GOLD"), arr(vec![s("VIP"), s("GOLD")])],
            1.0,
        ),
        (
            "[]any fails",
            vec![ls("value", "SILVER"), arr(vec![s("VIP"), s("GOLD")])],
            -1.0,
        ),
        (
            "[]any int64 in string elements",
            vec![lit("value", 2i64), arr(vec![s("1"), s("2")])],
            1.0,
        ),
        (
            "[]any string in int64 elements",
            vec![ls("value", "2"), arr(vec![rc(1i64), rc(2i64)])],
            1.0,
        ),
        (
            "[]any json.Number in int64 elements",
            vec![lit_rc("value", json_two), arr(vec![rc(2i64)])],
            1.0,
        ),
        (
            "[]any other number",
            vec![lit("value", 3i64), arr(vec![rc(1i64), s("2")])],
            -1.0,
        ),
        (
            "[]any element not trimmed",
            vec![ls("value", "GOLD"), arr(vec![s(" GOLD")])],
            -1.0,
        ),
        (
            "[]any element not split",
            vec![ls("value", "a"), arr(vec![s("a,b")])],
            -1.0,
        ),
        (
            "[]any comma element exact",
            vec![ls("value", "a,b"), arr(vec![s("a,b")])],
            1.0,
        ),
        (
            "[]any case sensitive",
            vec![ls("value", "gold"), arr(vec![s("GOLD")])],
            -1.0,
        ),
        (
            "[]any bool element",
            vec![lit("value", true), arr(vec![s("true")])],
            1.0,
        ),
        ("[]any empty", vec![ls("value", "GOLD"), arr(vec![])], -1.0),
        (
            "[]any nil",
            vec![ls("value", "GOLD"), lit("list", ())],
            -1.0,
        ),
        ("[]any missing value", vec![arr(vec![s("GOLD")])], -1.0),
        (
            "[]any nil value is never a member, not even of nil",
            vec![lit("value", ()), arr(vec![nil()])],
            -1.0,
        ),
        (
            "[]any nil value vs strings",
            vec![lit("value", ()), arr(vec![s(""), s("GOLD")])],
            -1.0,
        ),
        (
            "[]string holds",
            vec![ls("value", "GOLD"), lit("list", strs(&["VIP", "GOLD"]))],
            1.0,
        ),
        (
            "[]string int64 value",
            vec![lit("value", 2i64), lit("list", strs(&["1", "2"]))],
            1.0,
        ),
        (
            "[]string fails",
            vec![ls("value", "SILVER"), lit("list", strs(&["VIP", "GOLD"]))],
            -1.0,
        ),
        (
            "[]string not trimmed",
            vec![ls("value", "GOLD"), lit("list", strs(&[" GOLD"]))],
            -1.0,
        ),
        (
            "[]string empty",
            vec![ls("value", ""), lit("list", Vec::<String>::new())],
            -1.0,
        ),
        (
            "ctx path value, ctx ref array",
            vec![at("value", &["grade"]), rf("list", &["allowed"])],
            1.0,
        ),
        (
            "comma string still works",
            vec![ls("value", "GOLD"), ls("list", "VIP, GOLD")],
            1.0,
        ),
    ];
    for (name, specs, want) in cases {
        let (v, fact) = run(is_in, &ctx, &specs);
        assert!(
            v == want && fact.is_some(),
            "IsIn {name}: got {v}; want {want}"
        );
        let (v, fact) = run(is_not_in, &ctx, &specs);
        assert!(
            v == -want && fact.is_some(),
            "IsNotIn {name}: got {v}; want {}",
            -want
        );
    }
}

/// 수 비교 표(Go TestIsGreaterThan 등). `up`은 value가 target보다 클 때 holds인 규칙
/// (greater than, at least)의 값 묶음이고, 아니면 less than·at most의 묶음이다.
fn numeric_cases(up: bool, wants: [f64; 12]) -> Vec<(&'static str, Vec<Rc<dyn Spec>>, f64)> {
    let (hold, fail, ref_target) = if up {
        (701i64, 699i64, "699")
    } else {
        (699, 701, "701")
    };
    let hold_s = if up { "701" } else { "699" };
    let specs: Vec<(&'static str, Vec<Rc<dyn Spec>>)> = vec![
        (
            "holds int64",
            vec![lit("value", hold), lit("target", 700i64)],
        ),
        (
            "fails int64",
            vec![lit("value", fail), lit("target", 700i64)],
        ),
        (
            "boundary equal int64",
            vec![lit("value", 700i64), lit("target", 700i64)],
        ),
        (
            "float vs int",
            vec![lit("value", 700.5f64), lit("target", 700i64)],
        ),
        (
            "numeric string",
            vec![ls("value", hold_s), ls("target", "700")],
        ),
        ("missing value", vec![lit("target", 700i64)]),
        (
            "absent ctx path",
            vec![at("value", &["nope"]), lit("target", 700i64)],
        ),
        ("missing target", vec![lit("value", 1i64)]),
        (
            "type mismatch: not a number",
            vec![ls("value", "abc"), lit("target", 700i64)],
        ),
        (
            "type mismatch: bool",
            vec![lit("value", true), lit("target", 700i64)],
        ),
        (
            "ctx path",
            vec![at("value", &["score"]), lit("target", 700i64)],
        ),
        (
            "ctx ref",
            vec![rf("value", &["score"]), ls("target", ref_target)],
        ),
    ];
    specs
        .into_iter()
        .zip(wants)
        .map(|((n, s), w)| (n, s, w))
        .collect()
}

const GT: [f64; 12] = [1., -1., -1., 1., 1., -1., -1., -1., -1., -1., -1., 1.];
const LT: [f64; 12] = [1., -1., -1., -1., 1., -1., -1., -1., -1., -1., -1., 1.];
const AL: [f64; 12] = [1., -1., 1., 1., 1., -1., -1., -1., -1., -1., 1., 1.];
const AM: [f64; 12] = [1., -1., 1., -1., 1., -1., -1., -1., -1., -1., 1., 1.];

fn neg12(w: [f64; 12]) -> [f64; 12] {
    w.map(|x| -x)
}

#[test]
fn test_is_greater_than() {
    check_table(
        "IsGreaterThan",
        is_greater_than,
        &base_ctx(),
        numeric_cases(true, GT),
    );
}

#[test]
fn test_is_not_greater_than() {
    check_table(
        "IsNotGreaterThan",
        is_not_greater_than,
        &base_ctx(),
        numeric_cases(true, neg12(GT)),
    );
}

#[test]
fn test_is_less_than() {
    check_table(
        "IsLessThan",
        is_less_than,
        &base_ctx(),
        numeric_cases(false, LT),
    );
}

#[test]
fn test_is_not_less_than() {
    check_table(
        "IsNotLessThan",
        is_not_less_than,
        &base_ctx(),
        numeric_cases(false, neg12(LT)),
    );
}

#[test]
fn test_is_at_least() {
    check_table(
        "IsAtLeast",
        is_at_least,
        &base_ctx(),
        numeric_cases(true, AL),
    );
}

#[test]
fn test_is_not_at_least() {
    check_table(
        "IsNotAtLeast",
        is_not_at_least,
        &base_ctx(),
        numeric_cases(true, neg12(AL)),
    );
}

#[test]
fn test_is_at_most() {
    check_table(
        "IsAtMost",
        is_at_most,
        &base_ctx(),
        numeric_cases(false, AM),
    );
}

#[test]
fn test_is_not_at_most() {
    check_table(
        "IsNotAtMost",
        is_not_at_most,
        &base_ctx(),
        numeric_cases(false, neg12(AM)),
    );
}

/// is_true·is_not_true 표(Go TestIsTrue). 판정은 is_true 기준.
fn true_cases() -> Vec<(&'static str, Vec<Rc<dyn Spec>>, f64)> {
    vec![
        ("holds: bool", vec![lit("value", true)], 1.0),
        ("fails: bool", vec![lit("value", false)], -1.0),
        ("holds: string true", vec![ls("value", "true")], 1.0),
        ("boundary: case sensitive", vec![ls("value", "True")], -1.0),
        ("missing value", vec![], -1.0),
        ("absent ctx path", vec![at("value", &["nope"])], -1.0),
        ("type mismatch: int64 1", vec![lit("value", 1i64)], -1.0),
        ("ctx path", vec![at("value", &["flag"])], 1.0),
        ("ctx ref", vec![rf("value", &["flag"])], 1.0),
        ("absent ctx ref", vec![rf("value", &["nope"])], -1.0),
    ]
}

#[test]
fn test_is_true() {
    check_table("IsTrue", is_true, &base_ctx(), true_cases());
}

#[test]
fn test_is_not_true() {
    check_table("IsNotTrue", is_not_true, &base_ctx(), negate(true_cases()));
}

#[test]
fn test_non_finite() {
    let ctx = MapContext::new();
    let cases: Vec<(&str, Rule, Vec<Rc<dyn Spec>>, f64)> = vec![
        (
            "IsGreaterThan: \"Inf\" > limit",
            is_greater_than,
            vec![ls("value", "Inf"), lit("target", 100i64)],
            -1.0,
        ),
        (
            "IsGreaterThan: \"infinity\" > limit",
            is_greater_than,
            vec![ls("value", "infinity"), lit("target", 100i64)],
            -1.0,
        ),
        (
            "IsLessThan: \"-Inf\" < limit",
            is_less_than,
            vec![ls("value", "-Inf"), lit("target", 100i64)],
            -1.0,
        ),
        (
            "IsAtMost: float NaN",
            is_at_most,
            vec![lit("value", f64::NAN), lit("target", 100i64)],
            -1.0,
        ),
        (
            "IsAtLeast: target +Inf",
            is_at_least,
            vec![lit("value", 1i64), lit("target", f64::INFINITY)],
            -1.0,
        ),
        (
            "IsGreaterThan: finite holds",
            is_greater_than,
            vec![ls("value", "101"), lit("target", 100i64)],
            1.0,
        ),
        (
            "IsAtMost: finite holds",
            is_at_most,
            vec![lit("value", 99.5f64), lit("target", 100i64)],
            1.0,
        ),
    ];
    for (name, rule, specs, want) in cases {
        assert_eq!(run(rule, &ctx, &specs).0, want, "{name}");
    }
}

#[test]
fn test_null_value() {
    let body: AnyMap = HashMap::from([("password".to_string(), nil())]);
    let ctx = ctx_of(vec![("body", rc(body))]);
    let values: Vec<(&str, Rc<dyn Spec>)> = vec![
        ("null path", at("value", &["body", "password"])),
        ("null ref", rf("value", &["body", "password"])),
        ("absent ref", rf("value", &["body", "none"])),
        ("null literal", lit("value", ())),
        ("absent ctx key", at("value", &["none"])),
    ];
    let checks: Vec<(&str, Rule, f64)> = vec![
        ("IsEmpty", is_empty, 1.0),
        ("IsNotEmpty", is_not_empty, -1.0),
        ("Equals", equals, -1.0),
        ("IsIn", is_in, -1.0),
        ("IsTrue", is_true, -1.0),
        ("IsNotTrue", is_not_true, 1.0),
    ];
    for (name, v) in &values {
        for (op, rule, want) in &checks {
            let specs = vec![
                v.clone(),
                ls("target", ""),
                lit("list", vec![nil(), s("")] as AnyList),
            ];
            assert_eq!(run(*rule, &ctx, &specs).0, *want, "{name} {op}");
        }
    }
}

// Go의 형 있는 nil(nil 포인터·nil 맵) 경우는 Rust에 그런 값이 없어 옮기지 않았다:
// "<nil>" vs typed nil, typed nil vs typed nil, IsNotEmpty/IsEmpty typed nil pointer, IsNotEmpty nil map,
// IsIn typed nil in "<nil>". "pointer to value"는 `Rc<dyn Any>`로 한 번 더 싼 값으로 옮겼다.
#[test]
fn test_nil_spoof() {
    let ctx = MapContext::new();
    let ptr = || lit_rc("value", rc(rc(1i64)));
    let ptr_t = || lit_rc("target", rc(rc(1i64)));
    let cases: Vec<(&str, Rule, Vec<Rc<dyn Spec>>, f64)> = vec![
        (
            "Equals: both nil",
            equals,
            vec![lit("value", ()), lit("target", ())],
            -1.0,
        ),
        (
            "Equals: missing owner vs missing user",
            equals,
            vec![at("value", &["owner"]), at("target", &["user"])],
            -1.0,
        ),
        (
            "Equals: \"<nil>\" vs nil target",
            equals,
            vec![ls("value", "<nil>"), lit("target", ())],
            -1.0,
        ),
        (
            "Equals: normal values",
            equals,
            vec![lit("value", 7i64), ls("target", "7")],
            1.0,
        ),
        (
            "Equals: pointer to value",
            equals,
            vec![ptr(), ptr_t()],
            1.0,
        ),
        (
            "EqualsIgnoreCase: \"<NIL>\" vs nil",
            equals_ignore_case,
            vec![ls("value", "<NIL>"), lit("target", ())],
            -1.0,
        ),
        (
            "EqualsIgnoreCase: normal",
            equals_ignore_case,
            vec![ls("value", "A@X.test"), ls("target", "a@x.TEST")],
            1.0,
        ),
        (
            "NotEquals: \"<nil>\" vs nil",
            not_equals,
            vec![ls("value", "<nil>"), lit("target", ())],
            1.0,
        ),
        (
            "IsNotEmpty: empty slice",
            is_not_empty,
            vec![lit("value", Vec::<String>::new())],
            -1.0,
        ),
        (
            "IsNotEmpty: empty map",
            is_not_empty,
            vec![lit("value", AnyMap::new())],
            -1.0,
        ),
        (
            "IsNotEmpty: slice with element",
            is_not_empty,
            vec![lit("value", strs(&["admin"]))],
            1.0,
        ),
        (
            "IsNotEmpty: zero number",
            is_not_empty,
            vec![lit("value", 0i64)],
            1.0,
        ),
        (
            "IsEmpty: empty slice",
            is_empty,
            vec![lit("value", AnyList::new())],
            1.0,
        ),
        (
            "IsIn: empty value in empty list",
            is_in,
            vec![ls("value", ""), ls("list", "")],
            -1.0,
        ),
        (
            "IsIn: empty value in list with empty item",
            is_in,
            vec![ls("value", ""), ls("list", "a, ,b")],
            -1.0,
        ),
        (
            "IsIn: normal member",
            is_in,
            vec![ls("value", "b"), ls("list", "a, ,b")],
            1.0,
        ),
    ];
    for (name, rule, specs, want) in cases {
        assert_eq!(run(rule, &ctx, &specs).0, want, "{name}");
    }
}

#[test]
fn collection_evidence() {
    let c = MapContext::new();
    let (v, f) = run(
        has_duplicates,
        &c,
        &[lit("list", strs(&["a", "b", "a", "b"]))],
    );
    assert_eq!(v, 1.0);
    assert_eq!(fmt_v(f.unwrap().actual.as_ref()), "a");
    assert!(run(
        has_duplicates,
        &c,
        &[lit("list", vec![s("a"), s("a"), rc(false)])]
    )
    .1
    .is_none());
    let m = AnyMap::from([("k".into(), nil())]);
    assert_eq!(
        run(has_key, &c, &[lit("value", m.clone()), ls("key", "k")]).0,
        1.0
    );
    assert_eq!(
        run(count_exceeds, &c, &[lit("value", m), lit("max", 0i64)]).0,
        1.0
    );
    assert_eq!(
        run(
            matches_pattern,
            &c,
            &[ls("value", "abc"), ls("pattern", "^a")]
        )
        .0,
        1.0
    );
    let (v, e) = matches_pattern(&c, &[ls("value", "abc"), ls("pattern", "[")]).unwrap();
    assert_eq!(v, -1.0);
    assert!(e.unwrap().is::<Box<dyn Error>>());
}
#[test]
fn each_callback_stops_and_isolates() {
    fn visit(c: &dyn tangine::Context, b: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
        assert!(c.get("seen").is_none());
        c.set("seen", rc(true));
        if tangine::arg::<i64>(c, b, "item")? == 2 {
            return Err("stop".into());
        }
        Ok(())
    }
    let err = each(
        &MapContext::new(),
        &[
            lit("items", vec![1i64, 2, 3]),
            lit("do", visit as tangine::DoFn),
        ],
    )
    .unwrap_err();
    assert_eq!(err.to_string(), "Each[1]: stop");
}
