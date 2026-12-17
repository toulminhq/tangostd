use std::any::Any;
use std::collections::HashMap;
use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, InSpec, MapContext, Spec};

use super::arg_num::arg_num;
use super::classify::classify;
use super::spec_of::spec_of;
use super::*;
use crate::internal::testutil::{ctx_of, lit, lit_rc};
use crate::internal::{nil, AnyMap};

type RuleFn =
    fn(&dyn Context, &[Rc<dyn Spec>]) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>;

/// mock_classifier_test.go, mock_classifier_predict_test.go
#[derive(Default)]
struct MockClassifier {
    scores: HashMap<String, f64>,
}

impl Classifier for MockClassifier {
    fn predict(&self, _text: &str, category: &str) -> f64 {
        self.scores.get(category).copied().unwrap_or(0.0)
    }
}

fn mock(category: &str, score: f64) -> Rc<dyn Classifier> {
    Rc::new(MockClassifier {
        scores: HashMap::from([(category.to_string(), score)]),
    })
}

fn cspec(category: &str, score: f64) -> Rc<dyn Spec> {
    Rc::new(ClassifierSpec {
        classifier: Some(mock(category, score)),
    })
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

fn ev_f64(ev: &Option<Rc<dyn Any>>) -> Option<f64> {
    ev.as_ref().and_then(|e| e.downcast_ref::<f64>()).copied()
}

/// 경로 입력(`with_spec`용).
fn p(name: &str, path: &[&str]) -> InSpec {
    InSpec {
        name: name.into(),
        path: path.iter().map(|s| s.to_string()).collect(),
        ..Default::default()
    }
}

fn pin(name: &str, path: &[&str]) -> Rc<dyn Spec> {
    Rc::new(p(name, path))
}

/// Go `ctx.Set("author", &Author{...})`: Rust 경로는 map만 걸으므로 필드 map을 넣는다.
fn author_ctx(a: Author) -> MapContext {
    ctx_of(vec![("author", rc(author_fields(&a)))])
}

fn channel_ctx(c: Channel) -> MapContext {
    ctx_of(vec![("channel", rc(channel_fields(&c)))])
}

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/moderate"))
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
    assert!(arg_num(&ctx, &r#in(rc("x".to_string())), "n").is_err());
    assert!(arg_num(&ctx, &r#in(rc(f64::NAN)), "n").is_err());
    assert!(arg_num(&ctx, &r#in(rc(f64::NEG_INFINITY)), "n").is_err());
    let e = arg_num(&ctx, &[], "n").unwrap_err();
    assert_eq!(e.to_string(), "moderate: missing input \"n\"");
}

// classify_test.go
#[test]
fn test_classify() {
    let ctx = MapContext::new();
    let mc = mock("spam", 0.9);
    let body = || lit("body", "buy now".to_string());
    let with_spec = vec![
        body(),
        spec(ClassifierSpec {
            classifier: Some(mc.clone()),
        }),
    ];
    assert_eq!(classify(&ctx, &with_spec, "spam").unwrap(), 0.9, "spec");
    assert_eq!(
        classify(&ctx, &[lit("classifier", mc.clone()), body()], "nsfw").unwrap(),
        0.0,
        "input"
    );
    assert!(classify(&ctx, &[body()], "spam").is_err(), "no classifier");
    assert!(
        classify(&ctx, &[body(), lit_rc("classifier", nil())], "spam").is_err(),
        "nil classifier"
    );
    assert!(
        classify(&ctx, &[body(), spec(ClassifierSpec::default())], "spam").is_err(),
        "nil ClassifierSpec.Classifier"
    );
    let e = classify(&ctx, &[body(), spec(ClassifierSpec::default())], "spam").unwrap_err();
    assert_eq!(e.to_string(), "moderate: classifier is nil");
    assert!(
        classify(&ctx, &[cspec("spam", 0.9)], "spam").is_err(),
        "no body"
    );
}

// non_finite_test.go
#[test]
fn test_non_finite() {
    let ctx = MapContext::new();
    let (v, ev) = is_trusted_user(
        &ctx,
        &[lit("trust-score", f64::INFINITY), lit("min-score", 0.5)],
    )
    .unwrap();
    assert!(v == -1.0 && is_err(&ev), "+Inf trust score");
    let (v, _) = is_trusted_user(&ctx, &[lit("trust-score", 0.9), lit("min-score", 0.5)]).unwrap();
    assert_eq!(v, 1.0, "trusted");
}

fn min_posts(n: i64) -> Rc<dyn Spec> {
    spec(MinPostsSpec { min_posts: n })
}

fn trust(min: f64) -> Rc<dyn Spec> {
    spec(TrustScoreSpec { min_score: min })
}

// rule_has_min_posts_test.go: Go `int`는 `isize`다.
#[test]
fn test_has_min_posts_rule() {
    let ctx = MapContext::new();
    let count = |v: Rc<dyn Any>| lit_rc("post-count", v);
    let min_in = |v: i64| lit("min-posts", v);
    let check = |name: &str, specs: Vec<Rc<dyn Spec>>, want: f64, want_err: bool| {
        let (v, ev) = has_min_posts(&ctx, &specs).unwrap();
        assert!(
            v == want && ev.is_some() == want_err && (!want_err || is_err(&ev)),
            "{name}: {v}"
        );
    };
    check(
        "spec equal",
        vec![count(rc(10isize)), min_posts(10)],
        1.0,
        false,
    );
    check(
        "spec wins, below",
        vec![min_posts(10), count(rc(5isize)), min_in(1)],
        -1.0,
        false,
    );
    check(
        "input above",
        vec![count(rc(100i64)), min_in(10)],
        1.0,
        false,
    );
    check("no criterion", vec![count(rc(100isize))], -1.0, true);
    check(
        "non-number count",
        vec![count(rc("many".to_string())), min_posts(10)],
        -1.0,
        true,
    );
}

/// optional bool 규칙(rule_is_adult_channel_test.go, rule_is_verified_user_test.go).
fn check_opt_bool_rule(rule: RuleFn, name: &str) {
    let ctx = MapContext::new();
    let (v, ev) = rule(&ctx, &[lit(name, true)]).unwrap();
    assert!(v == 1.0 && ev.is_none(), "{name} true");
    let (v, ev) = rule(&ctx, &[lit(name, false)]).unwrap();
    assert!(v == -1.0 && ev.is_none(), "{name} false");
    let (v, ev) = rule(&ctx, &[]).unwrap();
    assert!(v == -1.0 && ev.is_none(), "{name} missing");
    let (v, ev) = rule(&ctx, &[lit(name, "yes".to_string())]).unwrap();
    assert!(v == -1.0 && is_err(&ev), "{name} non-bool");
}

// rule_is_adult_channel_test.go
#[test]
fn test_is_adult_channel_rule() {
    check_opt_bool_rule(is_adult_channel, "age-gated");
}

// rule_is_verified_user_test.go
#[test]
fn test_is_verified_user_rule() {
    check_opt_bool_rule(is_verified_user, "verified");
}

/// channel-type 규칙(rule_is_educational_test.go, rule_is_news_context_test.go).
fn check_channel_type_rule(rule: RuleFn, want: &str) {
    let ctx = MapContext::new();
    let (v, ev) = rule(&ctx, &[lit("channel-type", want.to_string())]).unwrap();
    assert!(v == 1.0 && ev.is_none(), "{want}");
    let (v, ev) = rule(&ctx, &[lit("channel-type", "general".to_string())]).unwrap();
    assert!(v == -1.0 && ev.is_none(), "general");
    let (v, ev) = rule(&ctx, &[]).unwrap();
    assert!(v == -1.0 && is_err(&ev), "missing");
    let (v, ev) = rule(&ctx, &[lit("channel-type", 1isize)]).unwrap();
    assert!(v == -1.0 && is_err(&ev), "non-string");
}

// rule_is_educational_test.go
#[test]
fn test_is_educational_rule() {
    check_channel_type_rule(is_educational, "education");
}

// rule_is_news_context_test.go
#[test]
fn test_is_news_context_rule() {
    check_channel_type_rule(is_news_context, "news");
}

// rule_is_trusted_user_test.go
#[test]
fn test_is_trusted_user_rule() {
    let ctx = MapContext::new();
    let score = |v: Rc<dyn Any>| lit_rc("trust-score", v);
    let min_in = |v: Rc<dyn Any>| lit_rc("min-score", v);
    let check = |name: &str, specs: Vec<Rc<dyn Spec>>, want: f64, want_err: bool| {
        let (v, ev) = is_trusted_user(&ctx, &specs).unwrap();
        assert!(
            v == want && ev.is_some() == want_err && (!want_err || is_err(&ev)),
            "{name}: {v}"
        );
    };
    check("spec equal", vec![score(rc(0.9)), trust(0.9)], 1.0, false);
    check(
        "spec wins, below",
        vec![trust(0.9), score(rc(0.5)), min_in(rc(0.1))],
        -1.0,
        false,
    );
    check(
        "input above",
        vec![score(rc(0.95)), min_in(rc(0.9))],
        1.0,
        false,
    );
    check(
        "int64 below",
        vec![score(rc(0i64)), min_in(rc(1i64))],
        -1.0,
        false,
    );
    check("no criterion", vec![score(rc(0.95))], -1.0, true);
    check(
        "non-number score",
        vec![score(rc("high".to_string())), trust(0.9)],
        -1.0,
        true,
    );
}

// spec_of_test.go
#[test]
fn test_spec_of() {
    let specs = vec![lit("trust-score", 0.5), trust(0.9)];
    assert_eq!(
        spec_of::<TrustScoreSpec>(&specs),
        Some(&TrustScoreSpec { min_score: 0.9 })
    );
    assert!(std::ptr::eq(
        spec_of::<TrustScoreSpec>(&specs).unwrap() as *const TrustScoreSpec as *const u8,
        Rc::as_ptr(&specs[1]) as *const u8
    ));
    assert!(spec_of::<MinPostsSpec>(&specs).is_none());
    assert!(spec_of::<TrustScoreSpec>(&[]).is_none());
}

// test_classifier_spec_name_test.go
#[test]
fn test_classifier_spec_spec_name() {
    let sp = ClassifierSpec {
        classifier: Some(Rc::new(MockClassifier::default())),
    };
    assert_eq!(sp.spec_name(), "ClassifierSpec");
}

// test_classifier_spec_validate_test.go
#[test]
fn test_classifier_spec_validate() {
    assert!(ClassifierSpec { classifier: None }.validate().is_err());
    let ok = ClassifierSpec {
        classifier: Some(Rc::new(MockClassifier::default())),
    };
    assert!(ok.validate().is_ok());
}

// test_has_min_posts_branches_test.go
#[test]
fn test_has_min_posts_branches() {
    let count = || pin("post-count", &["author", "PostCount"]);
    let ctx = author_ctx(Author {
        post_count: 100,
        ..Default::default()
    });
    let (v, ev) = has_min_posts(&ctx, &[count()]).unwrap();
    assert!(v == -1.0 && is_err(&ev), "NoCriterion");
    let ctx = ctx_of(vec![("author", rc("not-an-author".to_string()))]);
    let (v, ev) = has_min_posts(&ctx, &[count(), min_posts(10)]).unwrap();
    assert!(v == -1.0 && is_err(&ev), "NonAuthor");
}

// test_has_min_posts_test.go
#[test]
fn test_has_min_posts() {
    for (name, count, min, want) in [("enough", 100, 10, 1.0), ("not enough", 5, 10, -1.0)] {
        let ctx = author_ctx(Author {
            post_count: count,
            ..Default::default()
        });
        let specs = vec![pin("post-count", &["author", "PostCount"]), min_posts(min)];
        assert_eq!(has_min_posts(&ctx, &specs).unwrap().0, want, "{name}");
    }
}

fn not_channel() -> MapContext {
    ctx_of(vec![("channel", rc("not-a-channel".to_string()))])
}

// test_is_adult_channel_branches_test.go
#[test]
fn test_is_adult_channel_non_channel() {
    let specs = [pin("age-gated", &["channel", "AgeGated"])];
    assert_eq!(is_adult_channel(&not_channel(), &specs).unwrap().0, -1.0);
}

// test_is_adult_channel_test.go
#[test]
fn test_is_adult_channel() {
    let specs = [pin("age-gated", &["channel", "AgeGated"])];
    for (name, gated, want) in [("match", true, 1.0), ("no match", false, -1.0)] {
        let ctx = channel_ctx(Channel {
            age_gated: gated,
            ..Default::default()
        });
        assert_eq!(is_adult_channel(&ctx, &specs).unwrap().0, want, "{name}");
    }
}

// test_is_educational_branches_test.go, test_is_news_context_branches_test.go
#[test]
fn test_channel_type_non_channel() {
    let specs = [pin("channel-type", &["channel", "Type"])];
    assert_eq!(is_educational(&not_channel(), &specs).unwrap().0, -1.0);
    assert_eq!(is_news_context(&not_channel(), &specs).unwrap().0, -1.0);
}

// test_is_educational_test.go, test_is_news_context_test.go
#[test]
fn test_channel_type_rules() {
    let specs = [pin("channel-type", &["channel", "Type"])];
    for (rule, want_type) in [
        (is_educational as RuleFn, "education"),
        (is_news_context as RuleFn, "news"),
    ] {
        for (name, t, want) in [("match", want_type, 1.0), ("no match", "general", -1.0)] {
            let ctx = channel_ctx(Channel {
                r#type: t.into(),
                ..Default::default()
            });
            assert_eq!(rule(&ctx, &specs).unwrap().0, want, "{want_type} {name}");
        }
    }
}

// test_is_trusted_user_branches_test.go
#[test]
fn test_is_trusted_user_branches() {
    let score = || pin("trust-score", &["author", "TrustScore"]);
    let ctx = author_ctx(Author {
        trust_score: 0.95,
        ..Default::default()
    });
    let (v, ev) = is_trusted_user(&ctx, &[score()]).unwrap();
    assert!(v == -1.0 && is_err(&ev), "NoCriterion");
    let ctx = ctx_of(vec![("author", rc("not-an-author".to_string()))]);
    let (v, ev) = is_trusted_user(&ctx, &[score(), trust(0.9)]).unwrap();
    assert!(v == -1.0 && is_err(&ev), "NonAuthor");
}

// test_is_trusted_user_test.go
#[test]
fn test_is_trusted_user() {
    for (name, score, min, want) in [
        ("trusted", 0.95, 0.9, 1.0),
        ("not trusted", 0.5, 0.9, -1.0),
        ("equal", 0.9, 0.9, 1.0),
    ] {
        let ctx = author_ctx(Author {
            trust_score: score,
            ..Default::default()
        });
        let specs = vec![pin("trust-score", &["author", "TrustScore"]), trust(min)];
        assert_eq!(is_trusted_user(&ctx, &specs).unwrap().0, want, "{name}");
    }
}

// test_is_verified_user_branches_test.go
#[test]
fn test_is_verified_user_non_author() {
    let ctx = ctx_of(vec![("author", rc("not-an-author".to_string()))]);
    let specs = [pin("verified", &["author", "Verified"])];
    assert_eq!(is_verified_user(&ctx, &specs).unwrap().0, -1.0);
}

// test_is_verified_user_test.go
#[test]
fn test_is_verified_user() {
    let specs = [pin("verified", &["author", "Verified"])];
    for (name, verified, want) in [("verified", true, 1.0), ("not verified", false, -1.0)] {
        let ctx = author_ctx(Author {
            verified,
            ..Default::default()
        });
        assert_eq!(is_verified_user(&ctx, &specs).unwrap().0, want, "{name}");
    }
}

// test_min_posts_spec_name_test.go
#[test]
fn test_min_posts_spec_spec_name() {
    assert_eq!(MinPostsSpec { min_posts: 10 }.spec_name(), "MinPostsSpec");
}

// test_min_posts_spec_validate_test.go
#[test]
fn test_min_posts_spec_validate() {
    assert!(MinPostsSpec { min_posts: -1 }.validate().is_err());
    assert!(MinPostsSpec { min_posts: 5 }.validate().is_ok());
}

// test_trust_score_spec_name_test.go
#[test]
fn test_trust_score_spec_spec_name() {
    assert_eq!(
        TrustScoreSpec { min_score: 0.9 }.spec_name(),
        "TrustScoreSpec"
    );
}

// test_trust_score_spec_validate_test.go
#[test]
fn test_trust_score_spec_validate() {
    assert!(TrustScoreSpec { min_score: -0.1 }.validate().is_err());
    assert!(TrustScoreSpec { min_score: 1.1 }.validate().is_err());
    assert!(TrustScoreSpec { min_score: 0.5 }.validate().is_ok());
}

/// 작성자를 Go 필드 이름 map으로 바꾼다.
fn author_fields(a: &Author) -> AnyMap {
    AnyMap::from([
        ("ID".to_string(), Rc::new(a.id.clone()) as Rc<dyn Any>),
        ("Verified".to_string(), Rc::new(a.verified)),
        ("PostCount".to_string(), Rc::new(a.post_count)),
        ("TrustScore".to_string(), Rc::new(a.trust_score)),
    ])
}

/// 채널을 Go 필드 이름 map으로 바꾼다.
fn channel_fields(c: &Channel) -> AnyMap {
    AnyMap::from([
        ("ID".to_string(), Rc::new(c.id.clone()) as Rc<dyn Any>),
        ("Type".to_string(), Rc::new(c.r#type.clone())),
        ("AgeGated".to_string(), Rc::new(c.age_gated)),
    ])
}

#[test]
fn test_classification_exceeds() {
    let c = MapContext::new();
    for (score, want) in [(0.75, -1.), (0.751, 1.), (f64::NAN, -1.)] {
        let (v, ev) = classification_exceeds(
            &c,
            &[
                lit("category", "custom".to_string()),
                lit("body", "body".to_string()),
                lit("threshold", 0.75),
                cspec("custom", score),
            ],
        )
        .unwrap();
        assert_eq!(v, want);
        if score.is_nan() {
            assert!(is_err(&ev));
        } else {
            assert_eq!(ev_f64(&ev), Some(score));
        }
    }
}
