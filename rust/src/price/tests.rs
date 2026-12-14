use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, Graph, InSpec, MapContext, Spec};

use super::build_price_context::build_price_context;
use super::calc_discount::calc_discount;
use super::discount_arg::discount_arg;
use super::num_arg::num_arg;
use super::*;
use crate::internal::testutil::{at, ctx_of, lit, lit_rc};
use crate::internal::{nil, AnyMap};

type RuleFn =
    fn(&dyn Context, &[Rc<dyn Spec>]) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>;

/// test_user_test.go
#[derive(Debug, Clone, Default)]
#[allow(dead_code)]
struct TestUser {
    id: String,
    membership: String,
}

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

fn ev_discount(ev: &Option<Rc<dyn Any>>) -> Option<DiscountSpec> {
    ev.as_ref()
        .and_then(|e| e.downcast_ref::<DiscountSpec>())
        .cloned()
}

/// 경로 입력 `InSpec{Name, Path: [path]}`(`with_spec`용).
fn p(name: &str, path: &str) -> InSpec {
    InSpec {
        name: name.into(),
        path: vec![path.into()],
        ..Default::default()
    }
}

fn disc(name: &str, rate: f64, fixed: f64) -> DiscountSpec {
    DiscountSpec {
        name: s(name),
        rate,
        fixed,
        ..Default::default()
    }
}

fn coupon(code: &str, min_price: f64) -> Coupon {
    Coupon {
        code: s(code),
        min_price,
    }
}

fn promo(name: &str, active: bool) -> Promotion {
    Promotion {
        name: s(name),
        active,
    }
}

fn member(level: &str, discount: Option<DiscountSpec>) -> MemberSpec {
    MemberSpec {
        level: s(level),
        discount,
    }
}

/// `(이름, specs, want, want_ev, want_err)` 표를 규칙에 돌린다. 오류가 아니면 증거도 본다.
fn run_cases(
    rule: RuleFn,
    ctx: &dyn Context,
    cases: Vec<(&str, Vec<Rc<dyn Spec>>, f64, Option<DiscountSpec>, bool)>,
) {
    for (name, specs, want, want_ev, want_err) in cases {
        let (got, ev) = rule(ctx, &specs).unwrap();
        let err = is_err(&ev);
        assert!(
            got == want && err == want_err && (err || ev_discount(&ev) == want_ev),
            "{name}: got {got}, err {err}, ev {:?}; want {want}, {want_ev:?} (wantErr {want_err})",
            ev_discount(&ev)
        );
    }
}

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/price"))
        .unwrap();
}

// discount_arg_test.go
#[test]
fn test_discount_arg() {
    let sp = disc("spec", 0.0, 0.0);
    let literal = disc("literal", 0.0, 0.0);
    let from_ctx = disc("ctx", 0.0, 0.0);
    let ctx = ctx_of(vec![("discount", rc(from_ctx.clone()))]);
    let cases: Vec<(&str, Vec<Rc<dyn Spec>>, Option<DiscountSpec>)> = vec![
        (
            "typed spec wins",
            vec![lit("discount", literal.clone()), spec(sp.clone())],
            Some(sp),
        ),
        (
            "discount input",
            vec![lit("discount", literal.clone())],
            Some(literal),
        ),
        (
            "discount from ctx path",
            vec![at("discount", &["discount"])],
            Some(from_ctx),
        ),
        ("missing", vec![], None),
        ("wrong type", vec![lit("discount", s("SAVE30"))], None),
        ("nil discount", vec![lit_rc("discount", nil())], None),
    ];
    for (name, specs, want) in cases {
        let got = discount_arg(&ctx, &specs);
        assert_eq!(got.is_err(), want.is_none(), "{name}");
        assert_eq!(got.ok(), want, "{name}");
    }
}

// non_finite_test.go
#[test]
fn test_non_finite() {
    let ctx = MapContext::new();
    let d = disc("SAVE", 0.1, 0.0);
    let coupons = vec![coupon("SAVE", 100.0)];
    let cases: Vec<(&str, RuleFn, Vec<Rc<dyn Spec>>, f64)> = vec![
        (
            "IsBulkOrder +Inf",
            is_bulk_order,
            vec![lit("quantity", f64::INFINITY), lit("min-quantity", 10i64)],
            -1.0,
        ),
        (
            "IsBulkOrder ok",
            is_bulk_order,
            vec![lit("quantity", 10i64), lit("min-quantity", 10i64)],
            1.0,
        ),
        (
            "HasCoupon NaN base price",
            has_coupon,
            vec![
                lit("discount", d.clone()),
                lit("base-price", f64::NAN),
                lit("coupons", coupons.clone()),
            ],
            -1.0,
        ),
        (
            "HasCoupon +Inf base price",
            has_coupon,
            vec![
                lit("discount", d.clone()),
                lit("base-price", f64::INFINITY),
                lit("coupons", coupons.clone()),
            ],
            -1.0,
        ),
        (
            "HasCoupon ok",
            has_coupon,
            vec![
                lit("discount", d.clone()),
                lit("base-price", 200.0),
                lit("coupons", coupons.clone()),
            ],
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
        ("float64", vec![lit("n", 9.99)], 9.99, false),
        ("int64", vec![lit("n", 50i64)], 50.0, false),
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
        "price: input \"n\": want a number, got string"
    );
}

fn coupon_graph(name: &str, d: DiscountSpec) -> Graph {
    let g = Graph::new(name);
    g.rule(has_coupon)
        .unwrap()
        .with_spec(p("base-price", "basePrice"))
        .unwrap()
        .with_spec(p("coupons", "coupons"))
        .unwrap()
        .with_spec(d)
        .unwrap();
    g
}

fn add_member_rule(g: &Graph, m: MemberSpec) {
    g.rule(is_member_level)
        .unwrap()
        .with_spec(p("membership", "membership"))
        .unwrap()
        .with_spec(m)
        .unwrap();
}

fn base_req() -> PurchaseRequest {
    PurchaseRequest {
        base_price: 100000.0,
        ..Default::default()
    }
}

// pricer_evaluate_clamped_to_base_price_case_test.go
#[test]
fn test_pricer_evaluate_clamped_to_base_price_case() {
    let g = coupon_graph("test:overbase", disc("A", 0.0, 80000.0));
    g.rule(has_active_promotion)
        .unwrap()
        .with_spec(p("promotions", "promotions"))
        .unwrap()
        .with_spec(disc("bf", 0.0, 80000.0))
        .unwrap();
    let pr = new_pricer(g, None);
    let req = base_req();
    let ctx = PriceContext {
        coupons: vec![coupon("A", 0.0)],
        promotions: vec![promo("bf", true)],
        ..Default::default()
    };
    let result = pr.evaluate(&req, &ctx).unwrap();
    assert_eq!(result.total_discount, req.base_price);
    assert_eq!(result.final_price, 0.0);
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

// pricer_evaluate_graph_error_case_test.go
#[test]
fn test_pricer_evaluate_graph_error_case() {
    let g = Graph::new("test:cycle");
    let ca = g.rule(cycle_a).unwrap();
    let cb = g.counter(cycle_b).unwrap();
    cb.attacks(&ca).unwrap();
    ca.attacks(&cb).unwrap();
    let pr = new_pricer(g, None);
    assert!(pr.evaluate(&base_req(), &PriceContext::default()).is_err());
}

// pricer_evaluate_nil_discount_evidence_case_test.go
#[test]
fn test_pricer_evaluate_nil_discount_evidence_case() {
    let g = Graph::new("test:nildiscount");
    add_member_rule(&g, member("basic", None));
    let pr = new_pricer(g, None);
    let ctx = PriceContext {
        membership: s("basic"),
        ..Default::default()
    };
    let result = pr.evaluate(&base_req(), &ctx).unwrap();
    assert!(result.applied_discounts.is_empty());
    assert_eq!(result.total_discount, 0.0);
}

fn non_discount_rule(
    _: &dyn Context,
    _: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    Ok((1.0, Some(rc(s("not-a-discount-spec")))))
}

// pricer_evaluate_non_discount_evidence_case_test.go
#[test]
fn test_pricer_evaluate_non_discount_evidence_case() {
    let g = Graph::new("test:nondiscount");
    g.rule(non_discount_rule).unwrap();
    let pr = new_pricer(g, None);
    let result = pr.evaluate(&base_req(), &PriceContext::default()).unwrap();
    assert!(result.applied_discounts.is_empty());
    assert_eq!(result.total_discount, 0.0);
}

fn cap(max: f64) -> Option<DiscountSpec> {
    Some(DiscountSpec {
        max,
        ..Default::default()
    })
}

fn coupon_ctx(code: &str) -> PriceContext {
    PriceContext {
        coupons: vec![coupon(code, 0.0)],
        ..Default::default()
    }
}

// pricer_evaluate_total_cap_max_not_positive_case_test.go
#[test]
fn test_pricer_evaluate_total_cap_max_not_positive_case() {
    let pr = new_pricer(coupon_graph("test:capzero", disc("A", 0.2, 0.0)), cap(0.0));
    let result = pr.evaluate(&base_req(), &coupon_ctx("A")).unwrap();
    assert!(
        (result.total_discount - 20000.0).abs() <= 0.01,
        "{}",
        result.total_discount
    );
}

// pricer_evaluate_total_cap_not_exceeded_case_test.go
#[test]
fn test_pricer_evaluate_total_cap_not_exceeded_case() {
    let pr = new_pricer(
        coupon_graph("test:capnotexceeded", disc("A", 0.1, 0.0)),
        cap(50000.0),
    );
    let result = pr.evaluate(&base_req(), &coupon_ctx("A")).unwrap();
    assert!(
        (result.total_discount - 10000.0).abs() <= 0.01,
        "{}",
        result.total_discount
    );
}

// rule_has_active_promotion_test.go
#[test]
fn test_has_active_promotion_inputs() {
    let db = disc("blackfriday", 0.0, 5000.0);
    let promos = || at("promotions", &["promotions"]);
    let ctx = ctx_of(vec![(
        "promotions",
        rc(vec![promo("summer", false), promo("blackfriday", true)]),
    )]);
    run_cases(
        has_active_promotion,
        &ctx,
        vec![
            (
                "typed spec active",
                vec![promos(), spec(db.clone())],
                1.0,
                Some(db.clone()),
                false,
            ),
            (
                "discount input active",
                vec![promos(), lit("discount", db.clone())],
                1.0,
                Some(db.clone()),
                false,
            ),
            (
                "not active",
                vec![promos(), spec(disc("summer", 0.0, 0.0))],
                -1.0,
                None,
                false,
            ),
            ("missing discount", vec![promos()], -1.0, None, true),
            (
                "missing promotions",
                vec![spec(db.clone())],
                -1.0,
                None,
                true,
            ),
        ],
    );
}

// rule_has_coupon_test.go
#[test]
fn test_has_coupon_inputs() {
    let db = disc("SAVE30", 0.3, 0.0);
    let base = || at("base-price", &["basePrice"]);
    let coupons = || at("coupons", &["coupons"]);
    let ctx = ctx_of(vec![
        ("basePrice", rc(10000.0)),
        ("coupons", rc(vec![coupon("SAVE30", 5000.0)])),
    ]);
    run_cases(
        has_coupon,
        &ctx,
        vec![
            (
                "typed spec meets min",
                vec![base(), coupons(), spec(db.clone())],
                1.0,
                Some(db.clone()),
                false,
            ),
            (
                "discount input meets min",
                vec![base(), coupons(), lit("discount", db.clone())],
                1.0,
                Some(db.clone()),
                false,
            ),
            (
                "under min",
                vec![lit("base-price", 3000i64), coupons(), spec(db.clone())],
                -1.0,
                None,
                false,
            ),
            (
                "missing discount",
                vec![base(), coupons()],
                -1.0,
                None,
                true,
            ),
            (
                "missing base-price",
                vec![coupons(), spec(db.clone())],
                -1.0,
                None,
                true,
            ),
            (
                "missing coupons",
                vec![base(), spec(db.clone())],
                -1.0,
                None,
                true,
            ),
        ],
    );
}

// rule_is_already_discounted_test.go: Go의 타입 있는 nil map은 빈 map이다.
#[test]
fn test_is_already_discounted_inputs() {
    let meta = |m: AnyMap| vec![lit("request-metadata", m)];
    let ctx = ctx_of(vec![(
        "requestMetadata",
        rc(AnyMap::from([(s("discounted"), rc(true))])),
    )]);
    run_cases(
        is_already_discounted,
        &ctx,
        vec![
            (
                "discounted from ctx path",
                vec![at("request-metadata", &["requestMetadata"])],
                1.0,
                None,
                false,
            ),
            ("no key", meta(AnyMap::new()), -1.0, None, false),
            ("nil map", meta(AnyMap::new()), -1.0, None, false),
            (
                "non-bool value",
                meta(AnyMap::from([(s("discounted"), rc(s("yes")))])),
                -1.0,
                None,
                false,
            ),
            ("missing", vec![], -1.0, None, true),
            (
                "wrong type",
                vec![lit("request-metadata", s("not-a-map"))],
                -1.0,
                None,
                true,
            ),
        ],
    );
}

fn bulk(min_quantity: i64) -> Rc<dyn Spec> {
    spec(BulkOrderSpec { min_quantity })
}

// rule_is_bulk_order_test.go: ctx 경로의 Go `int`는 `isize`다.
#[test]
fn test_is_bulk_order_inputs() {
    let qty = || lit("quantity", 50i64);
    let ctx = ctx_of(vec![("quantity", rc(100isize))]);
    run_cases(
        is_bulk_order,
        &ctx,
        vec![
            ("missing quantity", vec![bulk(10)], -1.0, None, true),
            (
                "non-numeric quantity",
                vec![lit("quantity", s("many")), bulk(10)],
                -1.0,
                None,
                true,
            ),
            ("spec above", vec![qty(), bulk(10)], 1.0, None, false),
            ("spec equal", vec![qty(), bulk(50)], 1.0, None, false),
            ("spec below", vec![qty(), bulk(51)], -1.0, None, false),
            (
                "min-quantity input above",
                vec![qty(), lit("min-quantity", 50i64)],
                1.0,
                None,
                false,
            ),
            (
                "min-quantity input below",
                vec![qty(), lit("min-quantity", 100i64)],
                -1.0,
                None,
                false,
            ),
            ("min-quantity input missing", vec![qty()], -1.0, None, true),
            (
                "quantity int from ctx path",
                vec![at("quantity", &["quantity"]), bulk(100)],
                1.0,
                None,
                false,
            ),
        ],
    );
}

// rule_is_member_level_test.go: Go의 nil `*DiscountSpec` 증거는 증거 없음(`None`)이다.
#[test]
fn test_is_member_level_inputs() {
    let db = disc("gold", 0.1, 0.0);
    let gold = || at("membership", &["membership"]);
    let ctx = ctx_of(vec![("membership", rc(s("gold")))]);
    run_cases(
        is_member_level,
        &ctx,
        vec![
            (
                "missing membership",
                vec![spec(member("gold", Some(db.clone())))],
                -1.0,
                None,
                true,
            ),
            (
                "spec match",
                vec![gold(), spec(member("gold", Some(db.clone())))],
                1.0,
                Some(db.clone()),
                false,
            ),
            (
                "spec mismatch",
                vec![gold(), spec(member("vip", Some(db.clone())))],
                -1.0,
                None,
                false,
            ),
            (
                "empty membership",
                vec![lit("membership", s("")), lit("level", s(""))],
                -1.0,
                None,
                false,
            ),
            (
                "level input with discount",
                vec![gold(), lit("level", s("gold")), lit("discount", db.clone())],
                1.0,
                Some(db.clone()),
                false,
            ),
            (
                "level input without discount",
                vec![gold(), lit("level", s("gold"))],
                1.0,
                None,
                false,
            ),
            ("level input missing", vec![gold()], -1.0, None, true),
            (
                "discount wrong type",
                vec![gold(), lit("level", s("gold")), lit("discount", s("gold"))],
                -1.0,
                None,
                true,
            ),
        ],
    );
    // 증거 없음은 정말 None이다(Go typed nil).
    let (_, ev) = is_member_level(&ctx, &[gold(), lit("level", s("gold"))]).unwrap();
    assert!(ev.is_none());
}

// test_build_price_context_test.go
#[test]
fn test_build_price_context() {
    let req = PurchaseRequest {
        product_id: s("p-1"),
        quantity: 3,
        base_price: 9.99,
        metadata: AnyMap::from([(s("reqKey"), rc(s("reqVal")))]),
    };
    let pc = PriceContext {
        user: rc(s("alice")),
        membership: s("gold"),
        coupons: vec![coupon("SAVE10", 0.0)],
        promotions: vec![promo("summer", false)],
        metadata: AnyMap::from([(s("pcKey"), rc(s("pcVal")))]),
    };
    let ctx = build_price_context(&req, &pc);
    let get = |k: &str| ctx.get(k).unwrap_or_else(|| panic!("key {k:?} not set"));
    assert_eq!(get("productID").downcast_ref::<String>().unwrap(), "p-1");
    assert_eq!(*get("quantity").downcast_ref::<i64>().unwrap(), 3);
    assert_eq!(*get("basePrice").downcast_ref::<f64>().unwrap(), 9.99);
    assert_eq!(get("user").downcast_ref::<String>().unwrap(), "alice");
    assert_eq!(get("membership").downcast_ref::<String>().unwrap(), "gold");
    let rm = get("requestMetadata");
    assert_eq!(
        rm.downcast_ref::<AnyMap>().unwrap()["reqKey"]
            .downcast_ref::<String>()
            .unwrap(),
        "reqVal"
    );
    let cs = get("coupons");
    let cs = cs.downcast_ref::<Vec<Coupon>>().unwrap();
    assert!(cs.len() == 1 && cs[0].code == "SAVE10");
    let ps = get("promotions");
    let ps = ps.downcast_ref::<Vec<Promotion>>().unwrap();
    assert!(ps.len() == 1 && ps[0].name == "summer");
    let md = get("metadata");
    assert_eq!(
        md.downcast_ref::<AnyMap>().unwrap()["pcKey"]
            .downcast_ref::<String>()
            .unwrap(),
        "pcVal"
    );
}

// test_bulk_order_spec_name_test.go
#[test]
fn test_bulk_order_spec_spec_name() {
    assert_eq!(BulkOrderSpec::default().spec_name(), "BulkOrderSpec");
}

// test_bulk_order_spec_validate_test.go
#[test]
fn test_bulk_order_spec_validate() {
    assert!(BulkOrderSpec { min_quantity: 0 }.validate().is_err());
    assert!(BulkOrderSpec { min_quantity: -1 }.validate().is_err());
    assert!(BulkOrderSpec { min_quantity: 5 }.validate().is_ok());
    assert_eq!(
        BulkOrderSpec { min_quantity: -1 }
            .validate()
            .unwrap_err()
            .to_string(),
        "BulkOrderSpec: MinQuantity must be positive, got -1"
    );
}

// test_calc_discount_test.go
#[test]
fn test_calc_discount() {
    let d = |rate: f64, fixed: f64, min: f64, max: f64| DiscountSpec {
        name: s(""),
        rate,
        fixed,
        min,
        max,
    };
    for (name, base, sp, want) in [
        ("no min no max", 100.0, d(0.1, 5.0, 0.0, 0.0), 15.0),
        (
            "min set but not triggered",
            100.0,
            d(0.5, 0.0, 10.0, 0.0),
            50.0,
        ),
        (
            "min set and triggered",
            100.0,
            d(0.01, 0.0, 10.0, 0.0),
            10.0,
        ),
        (
            "max set but not triggered",
            100.0,
            d(0.1, 0.0, 0.0, 50.0),
            10.0,
        ),
        ("max set and triggered", 100.0, d(0.9, 0.0, 0.0, 20.0), 20.0),
        (
            "min and max set neither triggered",
            100.0,
            d(0.2, 0.0, 5.0, 50.0),
            20.0,
        ),
    ] {
        assert_eq!(calc_discount(base, &sp), want, "{name}");
    }
}

// test_discount_spec_name_test.go
#[test]
fn test_discount_spec_spec_name() {
    assert_eq!(DiscountSpec::default().spec_name(), "DiscountSpec");
}

// test_discount_spec_validate_test.go
#[test]
fn test_discount_spec_validate() {
    assert!(disc("", -0.1, 0.0).validate().is_err());
    assert!(disc("", 1.1, 0.0).validate().is_err());
    assert!(disc("", 0.5, -1.0).validate().is_err());
    assert!(disc("", 0.5, 5.0).validate().is_ok());
    assert_eq!(
        disc("", 1.1, 0.0).validate().unwrap_err().to_string(),
        "DiscountSpec: Rate must be between 0 and 1, got 1.100000"
    );
}

// test_has_active_promotion_branches_test.go
#[test]
fn test_has_active_promotion_branches() {
    let promos = || at("promotions", &["promotions"]);
    let db = disc("blackfriday", 0.0, 5000.0);
    // no discount spec or input
    let ctx = ctx_of(vec![("promotions", rc(vec![promo("blackfriday", true)]))]);
    let (got, ev) = has_active_promotion(&ctx, &[promos()]).unwrap();
    assert!(got == -1.0 && is_err(&ev));
    // promotions wrong type
    let ctx = ctx_of(vec![("promotions", rc(s("not-a-slice")))]);
    assert_eq!(
        has_active_promotion(&ctx, &[promos(), spec(db.clone())])
            .unwrap()
            .0,
        -1.0
    );
    // promotions unset
    assert_eq!(
        has_active_promotion(&MapContext::new(), &[promos(), spec(db)])
            .unwrap()
            .0,
        -1.0
    );
}

// test_has_active_promotion_test.go
#[test]
fn test_has_active_promotion() {
    let db = disc("blackfriday", 0.0, 5000.0);
    for (name, promos, want) in [
        ("active", vec![promo("blackfriday", true)], 1.0),
        ("inactive", vec![promo("blackfriday", false)], -1.0),
        ("wrong name", vec![promo("summer", true)], -1.0),
        ("no promos", vec![], -1.0),
    ] {
        let ctx = ctx_of(vec![("promotions", rc(promos))]);
        let (got, _) =
            has_active_promotion(&ctx, &[at("promotions", &["promotions"]), spec(db.clone())])
                .unwrap();
        assert_eq!(got, want, "{name}");
    }
}

// test_has_coupon_branches_test.go
#[test]
fn test_has_coupon_branches() {
    let base = || at("base-price", &["basePrice"]);
    let coupons = || at("coupons", &["coupons"]);
    let db = || spec(disc("SAVE30", 0.3, 0.0));
    let cs = || rc(vec![coupon("SAVE30", 5000.0)]);
    // no discount spec or input
    let ctx = ctx_of(vec![("basePrice", rc(10000.0)), ("coupons", cs())]);
    let (got, ev) = has_coupon(&ctx, &[base(), coupons()]).unwrap();
    assert!(got == -1.0 && is_err(&ev));
    // base price wrong type
    let ctx = ctx_of(vec![("basePrice", rc(s("not-a-float"))), ("coupons", cs())]);
    assert_eq!(
        has_coupon(&ctx, &[base(), coupons(), db()]).unwrap().0,
        -1.0
    );
    // coupons wrong type
    let ctx = ctx_of(vec![
        ("basePrice", rc(10000.0)),
        ("coupons", rc(s("not-a-slice"))),
    ]);
    assert_eq!(
        has_coupon(&ctx, &[base(), coupons(), db()]).unwrap().0,
        -1.0
    );
    // base price unset
    let ctx = ctx_of(vec![("coupons", cs())]);
    assert_eq!(
        has_coupon(&ctx, &[base(), coupons(), db()]).unwrap().0,
        -1.0
    );
}

// test_has_coupon_test.go
#[test]
fn test_has_coupon() {
    let specs = vec![
        at("base-price", &["basePrice"]),
        at("coupons", &["coupons"]),
        spec(disc("SAVE30", 0.3, 0.0)),
    ];
    for (name, base, coupons, want) in [
        (
            "has coupon, meets min",
            10000.0,
            vec![coupon("SAVE30", 5000.0)],
            1.0,
        ),
        (
            "has coupon, under min",
            3000.0,
            vec![coupon("SAVE30", 5000.0)],
            -1.0,
        ),
        ("no coupons", 10000.0, vec![], -1.0),
    ] {
        let ctx = ctx_of(vec![("basePrice", rc(base)), ("coupons", rc(coupons))]);
        assert_eq!(has_coupon(&ctx, &specs).unwrap().0, want, "{name}");
    }
}

// test_is_already_discounted_branches_test.go
#[test]
fn test_is_already_discounted_branches() {
    let meta = vec![at("request-metadata", &["requestMetadata"])];
    let ctx = ctx_of(vec![("requestMetadata", rc(s("not-a-map")))]);
    let (got, ev) = is_already_discounted(&ctx, &meta).unwrap();
    assert!(got == -1.0 && is_err(&ev), "metadata wrong type");
    assert_eq!(
        is_already_discounted(&MapContext::new(), &meta).unwrap().0,
        -1.0,
        "metadata unset"
    );
    let ctx = ctx_of(vec![(
        "requestMetadata",
        rc(AnyMap::from([(s("discounted"), rc(s("yes")))])),
    )]);
    assert_eq!(
        is_already_discounted(&ctx, &meta).unwrap().0,
        -1.0,
        "discounted wrong type"
    );
}

// test_is_already_discounted_test.go
#[test]
fn test_is_already_discounted() {
    let meta = vec![at("request-metadata", &["requestMetadata"])];
    for (name, m, want) in [
        (
            "discounted",
            AnyMap::from([(s("discounted"), rc(true))]),
            1.0,
        ),
        ("not discounted", AnyMap::new(), -1.0),
        ("nil meta", AnyMap::new(), -1.0),
    ] {
        let ctx = ctx_of(vec![("requestMetadata", rc(m))]);
        assert_eq!(
            is_already_discounted(&ctx, &meta).unwrap().0,
            want,
            "{name}"
        );
    }
}

// test_is_bulk_order_branches_test.go
#[test]
fn test_is_bulk_order_branches() {
    let qty = || at("quantity", &["quantity"]);
    let ctx = ctx_of(vec![("quantity", rc(100isize))]);
    let (got, ev) = is_bulk_order(&ctx, &[qty()]).unwrap();
    assert!(
        got == -1.0 && is_err(&ev),
        "no bulk spec or min-quantity input"
    );
    let ctx = ctx_of(vec![("quantity", rc(s("not-an-int")))]);
    assert_eq!(
        is_bulk_order(&ctx, &[qty(), bulk(50)]).unwrap().0,
        -1.0,
        "quantity wrong type"
    );
    assert_eq!(
        is_bulk_order(&MapContext::new(), &[qty(), bulk(50)])
            .unwrap()
            .0,
        -1.0,
        "quantity unset"
    );
}

// test_is_bulk_order_test.go
#[test]
fn test_is_bulk_order() {
    for (name, qty, min, want) in [
        ("bulk", 100isize, 50, 1.0),
        ("equal", 50, 50, 1.0),
        ("not bulk", 10, 50, -1.0),
    ] {
        let ctx = ctx_of(vec![("quantity", rc(qty))]);
        assert_eq!(
            is_bulk_order(&ctx, &[at("quantity", &["quantity"]), bulk(min)])
                .unwrap()
                .0,
            want,
            "{name}"
        );
    }
}

// test_is_member_level_branches_test.go
#[test]
fn test_is_member_level_branches() {
    let m = || at("membership", &["membership"]);
    let mb = || spec(member("basic", Some(DiscountSpec::default())));
    let ctx = ctx_of(vec![("membership", rc(s("basic")))]);
    let (got, ev) = is_member_level(&ctx, &[m()]).unwrap();
    assert!(got == -1.0 && is_err(&ev), "no member spec or level input");
    let ctx = ctx_of(vec![("membership", rc(123isize))]);
    assert_eq!(
        is_member_level(&ctx, &[m(), mb()]).unwrap().0,
        -1.0,
        "membership wrong type"
    );
    assert_eq!(
        is_member_level(&MapContext::new(), &[m(), mb()]).unwrap().0,
        -1.0,
        "membership unset"
    );
}

// test_is_member_level_nil_user_test.go
#[test]
fn test_is_member_level_nil_user() {
    let ctx = ctx_of(vec![("membership", rc(s("")))]);
    let specs = vec![
        at("membership", &["membership"]),
        spec(member("basic", Some(DiscountSpec::default()))),
    ];
    assert_eq!(is_member_level(&ctx, &specs).unwrap().0, -1.0);
}

// test_is_member_level_test.go
#[test]
fn test_is_member_level() {
    for (name, membership, level, want) in [
        ("basic match", "basic", "basic", 1.0),
        ("vip match", "vip", "vip", 1.0),
        ("mismatch", "basic", "gold", -1.0),
    ] {
        let ctx = ctx_of(vec![("membership", rc(s(membership)))]);
        let mb = member(level, Some(disc(level, 0.1, 0.0)));
        assert_eq!(
            is_member_level(&ctx, &[at("membership", &["membership"]), spec(mb)])
                .unwrap()
                .0,
            want,
            "{name}"
        );
    }
}

// test_member_spec_name_test.go
#[test]
fn test_member_spec_spec_name() {
    assert_eq!(MemberSpec::default().spec_name(), "MemberSpec");
}

// test_member_spec_validate_test.go
#[test]
fn test_member_spec_validate() {
    assert!(member("", None).validate().is_err());
    assert!(member("gold", None).validate().is_ok());
}

// test_new_pricer_test.go: Go는 그래프 포인터를 비교한다. Rust `Graph`는 같음을 드러내지
// 않으므로, 만든 뒤 원래 그래프에 규칙을 더해 Pricer의 그래프가 같은 그래프인지 본다.
#[test]
fn test_new_pricer() {
    // basic construction
    let g = Graph::new("test:new-pricer");
    let c = DiscountSpec {
        rate: 0.5,
        ..Default::default()
    };
    let pr = new_pricer(g.clone(), Some(c.clone()));
    assert_eq!(pr.total_cap, Some(c));
    g.rule(cycle_a).unwrap();
    let ctx: Rc<dyn Context> = Rc::new(MapContext::new());
    assert_eq!(pr.graph.evaluate(&ctx, None).unwrap().len(), 1);
    // nil total cap
    let pr = new_pricer(Graph::new("test:new-pricer-nil"), None);
    assert!(pr.total_cap.is_none());
}

fn member_ctx() -> PriceContext {
    PriceContext {
        user: rc(TestUser {
            membership: s("basic"),
            ..Default::default()
        }),
        membership: s("basic"),
        coupons: vec![coupon("A", 0.0)],
        ..Default::default()
    }
}

// test_pricer_applied_discounts_list_test.go
#[test]
fn test_pricer_applied_discounts_list() {
    let g = coupon_graph("test:list", disc("A", 0.1, 0.0));
    add_member_rule(&g, member("basic", Some(disc("basic", 0.05, 0.0))));
    let result = new_pricer(g, None)
        .evaluate(&base_req(), &member_ctx())
        .unwrap();
    assert_eq!(result.applied_discounts.len(), 2);
}

// test_pricer_fixed_discount_test.go
#[test]
fn test_pricer_fixed_discount() {
    let g = Graph::new("test:fixed");
    g.rule(has_active_promotion)
        .unwrap()
        .with_spec(p("promotions", "promotions"))
        .unwrap()
        .with_spec(disc("bf", 0.0, 5000.0))
        .unwrap();
    let ctx = PriceContext {
        promotions: vec![promo("bf", true)],
        ..Default::default()
    };
    let result = new_pricer(g, None).evaluate(&base_req(), &ctx).unwrap();
    assert!((result.total_discount - 5000.0).abs() <= 0.01);
}

// test_pricer_no_discount_test.go
#[test]
fn test_pricer_no_discount() {
    let pr = new_pricer(coupon_graph("test:none", disc("X", 0.1, 0.0)), None);
    let result = pr.evaluate(&base_req(), &PriceContext::default()).unwrap();
    assert_eq!(result.total_discount, 0.0);
}

// test_pricer_rate_discount_test.go
#[test]
fn test_pricer_rate_discount() {
    let pr = new_pricer(coupon_graph("test:rate", disc("SAVE30", 0.3, 0.0)), None);
    let result = pr.evaluate(&base_req(), &coupon_ctx("SAVE30")).unwrap();
    assert!((result.total_discount - 30000.0).abs() <= 0.01);
    assert_eq!(result.final_price, 70000.0);
    assert_eq!(result.base_price, 100000.0);
    assert!(!result.trace.is_empty(), "trace is collected");
}

// test_pricer_rate_with_max_test.go
#[test]
fn test_pricer_rate_with_max() {
    let d = DiscountSpec {
        name: s("BIG"),
        rate: 0.5,
        max: 30000.0,
        ..Default::default()
    };
    let pr = new_pricer(coupon_graph("test:max", d), None);
    let result = pr.evaluate(&base_req(), &coupon_ctx("BIG")).unwrap();
    assert!((result.total_discount - 30000.0).abs() <= 0.01);
}

// test_pricer_total_cap_test.go
#[test]
fn test_pricer_total_cap() {
    let g = coupon_graph("test:totalcap", disc("A", 0.2, 0.0));
    add_member_rule(&g, member("basic", Some(disc("basic", 0.1, 0.0))));
    let result = new_pricer(g, cap(25000.0))
        .evaluate(&base_req(), &member_ctx())
        .unwrap();
    assert!((result.total_discount - 25000.0).abs() <= 0.01);
}

#[test]
fn disputed_discount_is_not_applied() {
    let g = Graph::new("discount");
    let r = g
        .rule(|_: &dyn Context, _: &[Rc<dyn Spec>]| Ok((true, Some(rc(disc("C", 0.0, 100.0))))))
        .unwrap();
    g.counter(cycle_a).unwrap().attacks(&r).unwrap();
    let got = new_pricer(g, None)
        .evaluate(&base_req(), &PriceContext::default())
        .unwrap();
    assert!(got.applied_discounts.is_empty());
    assert_eq!(got.total_discount, 0.0);
    assert!(!got.trace.is_empty());
}
