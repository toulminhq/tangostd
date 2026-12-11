use std::any::Any;
use std::collections::HashMap;
use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, Graph, InSpec, MapContext, Spec};

use super::arg_num::arg_num;
use super::build_moderate_context::{author_fields, build_moderate_context, channel_fields};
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

/// rule_contains_*_test.go 공통: 임계값 위(spec), 임계값(입력 classifier), 분류기 없음.
fn check_contains_rule(rule: RuleFn, category: &str, th: f64) {
    let ctx = MapContext::new();
    let body = || lit("body", "text".to_string());
    let above = th + 0.01;
    let (v, ev) = rule(&ctx, &[body(), cspec(category, above)]).unwrap();
    assert!(
        v == 1.0 && ev_f64(&ev) == Some(above),
        "{category} above: {v}"
    );
    let (v, ev) = rule(&ctx, &[lit("classifier", mock(category, th)), body()]).unwrap();
    assert!(
        v == -1.0 && ev_f64(&ev) == Some(th),
        "{category} at threshold: {v}"
    );
    let (v, ev) = rule(&ctx, &[body()]).unwrap();
    assert!(v == -1.0 && is_err(&ev), "{category} no classifier");
}

// rule_contains_hate_speech_test.go
#[test]
fn test_contains_hate_speech_rule() {
    check_contains_rule(contains_hate_speech, "hate_speech", 0.8);
}

// rule_contains_nsfw_test.go
#[test]
fn test_contains_nsfw_rule() {
    check_contains_rule(contains_nsfw, "nsfw", 0.8);
}

// rule_contains_spam_test.go
#[test]
fn test_contains_spam_rule() {
    check_contains_rule(contains_spam, "spam", 0.7);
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

// test_build_moderate_context_test.go: author·channel은 Go 필드 이름 map이다.
#[test]
fn test_build_moderate_context() {
    let content = Content {
        body: "hello world".into(),
        media_urls: vec!["http://example.com/a.png".into()],
        content_type: "text".into(),
        metadata: AnyMap::from([("lang".to_string(), rc("en".to_string()))]),
    };
    let author = Author {
        id: "u1".into(),
        verified: true,
        post_count: 5,
        trust_score: 0.8,
    };
    let channel = Channel {
        id: "c1".into(),
        r#type: "public".into(),
        age_gated: false,
    };
    let cc = ContentContext {
        author: Some(author),
        channel: Some(channel),
        metadata: AnyMap::from([("source".to_string(), rc("web".to_string()))]),
    };
    let ctx = build_moderate_context(&content, &cc);
    let get = |k: &str| ctx.get(k).unwrap_or_else(|| panic!("{k} not set"));
    assert_eq!(get("body").downcast_ref::<String>().unwrap(), "hello world");
    assert!(get("mediaURLs").downcast_ref::<Vec<String>>().is_some());
    assert_eq!(get("contentType").downcast_ref::<String>().unwrap(), "text");
    assert!(get("contentMetadata").downcast_ref::<AnyMap>().is_some());
    let a = get("author");
    let a = a.downcast_ref::<AnyMap>().unwrap();
    assert_eq!(a["ID"].downcast_ref::<String>().unwrap(), "u1");
    assert!(*a["Verified"].downcast_ref::<bool>().unwrap());
    assert_eq!(*a["PostCount"].downcast_ref::<i64>().unwrap(), 5);
    assert_eq!(*a["TrustScore"].downcast_ref::<f64>().unwrap(), 0.8);
    let c = get("channel");
    let c = c.downcast_ref::<AnyMap>().unwrap();
    assert_eq!(c["ID"].downcast_ref::<String>().unwrap(), "c1");
    assert_eq!(c["Type"].downcast_ref::<String>().unwrap(), "public");
    assert!(!*c["AgeGated"].downcast_ref::<bool>().unwrap());
    assert!(get("metadata").downcast_ref::<AnyMap>().is_some());
    // nil 작성자·채널은 nil이다.
    let ctx = build_moderate_context(&content, &ContentContext::default());
    assert!(ctx.get("author").unwrap().is::<()>());
    assert!(ctx.get("channel").unwrap().is::<()>());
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

/// test_contains_*_branches_test.go, test_contains_*_test.go 공통.
fn check_contains_branches(rule: RuleFn, category: &str, high: f64) {
    let body = || pin("body", &["body"]);
    let text = || ctx_of(vec![("body", rc("test".to_string()))]);
    let (v, ev) = rule(&text(), &[body()]).unwrap();
    assert!(v == -1.0 && is_err(&ev), "{category} NoClassifier");
    let ctx = ctx_of(vec![("body", rc(123isize))]);
    let (v, ev) = rule(&ctx, &[body(), cspec(category, high)]).unwrap();
    assert!(v == -1.0 && is_err(&ev), "{category} NonStringBody");
    assert_eq!(
        rule(&text(), &[body(), cspec(category, 0.2)]).unwrap().0,
        -1.0,
        "{category} BelowThreshold"
    );
    assert_eq!(
        rule(&text(), &[body(), cspec(category, high)]).unwrap().0,
        1.0,
        "{category} above"
    );
}

// test_contains_hate_speech_branches_test.go, test_contains_hate_speech_test.go
#[test]
fn test_contains_hate_speech_branches() {
    check_contains_branches(contains_hate_speech, "hate_speech", 0.95);
}

// test_contains_nsfw_branches_test.go, test_contains_nsfw_test.go
#[test]
fn test_contains_nsfw_branches() {
    check_contains_branches(contains_nsfw, "nsfw", 0.95);
}

// test_contains_spam_branches_test.go, test_contains_spam_test.go
#[test]
fn test_contains_spam_branches() {
    check_contains_branches(contains_spam, "spam", 0.9);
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

fn verified_cc(r#type: &str) -> ContentContext {
    ContentContext {
        author: Some(Author {
            verified: true,
            ..Default::default()
        }),
        channel: Some(Channel {
            r#type: r#type.into(),
            ..Default::default()
        }),
        ..Default::default()
    }
}

fn hello() -> Content {
    Content {
        body: "hello".into(),
        ..Default::default()
    }
}

fn add_verified(g: &Graph) -> toulmin::Rule {
    g.rule(is_verified_user)
        .unwrap()
        .with_spec(p("verified", &["author", "Verified"]))
        .unwrap()
}

// test_review_allow_test.go
#[test]
fn test_review_allow() {
    let g = Graph::new("test:allow");
    add_verified(&g);
    let result = new_moderator(g)
        .review(&hello(), &verified_cc("general"))
        .unwrap();
    assert_eq!(result.action, Action::Allow, "got {}", result.action);
}

fn hate_graph(name: &str) -> (Graph, toulmin::Rule) {
    let g = Graph::new(name);
    let verified = add_verified(&g);
    let hate = g
        .counter(contains_hate_speech)
        .unwrap()
        .with_spec(p("body", &["body"]))
        .unwrap()
        .with_spec(ClassifierSpec {
            classifier: Some(mock("hate_speech", 0.95)),
        })
        .unwrap();
    hate.attacks(&verified).unwrap();
    (g, hate)
}

// test_review_block_test.go
#[test]
fn test_review_block() {
    let (g, _) = hate_graph("test:block");
    let content = Content {
        body: "hate content".into(),
        ..Default::default()
    };
    let result = new_moderator(g)
        .review(&content, &verified_cc("general"))
        .unwrap();
    assert_eq!(result.action, Action::Block, "got {}", result.action);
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

fn empty_cc() -> ContentContext {
    ContentContext {
        author: Some(Author::default()),
        channel: Some(Channel::default()),
        ..Default::default()
    }
}

// test_review_branches_test.go
#[test]
fn test_review_branches() {
    // Error
    let g = Graph::new("test:cycle");
    let a = g.rule(cycle_a).unwrap();
    let b = g.counter(cycle_b).unwrap();
    b.attacks(&a).unwrap();
    a.attacks(&b).unwrap();
    assert!(
        new_moderator(g).review(&hello(), &empty_cc()).is_err(),
        "cyclic defeat graph"
    );
    // EmptyGraph
    let result = new_moderator(Graph::new("test:empty"))
        .review(&hello(), &empty_cc())
        .unwrap();
    assert_eq!(result.action, Action::Block);
    assert!(!result.allowed);
    assert_eq!(result.verdict, -1.0);
    // Flag
    let g = Graph::new("test:flag");
    add_verified(&g).qualifier(0.6).unwrap();
    let result = new_moderator(g)
        .review(&hello(), &verified_cc("general"))
        .unwrap();
    assert_eq!(result.action, Action::Flag, "got {}", result.action);
    assert!(!result.allowed);
}

// test_review_news_defeat_test.go
#[test]
fn test_review_news_defeat() {
    let (g, hate) = hate_graph("test:news-defeat");
    let news = g
        .except(is_news_context)
        .unwrap()
        .with_spec(p("channel-type", &["channel", "Type"]))
        .unwrap();
    news.attacks(&hate).unwrap();
    let content = Content {
        body: "news quote with hate speech".into(),
        ..Default::default()
    };
    let result = new_moderator(g)
        .review(&content, &verified_cc("news"))
        .unwrap();
    assert_ne!(result.action, Action::Block, "news defeats hate");
}

// test_review_spam_trusted_defeat_test.go
#[test]
fn test_review_spam_trusted_defeat() {
    let g = Graph::new("test:trusted-defeat");
    let verified = add_verified(&g);
    let spam = g
        .counter(contains_spam)
        .unwrap()
        .with_spec(p("body", &["body"]))
        .unwrap()
        .with_spec(ClassifierSpec {
            classifier: Some(mock("spam", 0.9)),
        })
        .unwrap();
    let trusted = g
        .except(is_trusted_user)
        .unwrap()
        .with_spec(p("trust-score", &["author", "TrustScore"]))
        .unwrap()
        .with_spec(TrustScoreSpec { min_score: 0.9 })
        .unwrap();
    spam.attacks(&verified).unwrap();
    trusted.attacks(&spam).unwrap();
    let content = Content {
        body: "looks like spam".into(),
        ..Default::default()
    };
    let cc = ContentContext {
        author: Some(Author {
            verified: true,
            trust_score: 0.95,
            ..Default::default()
        }),
        channel: Some(Channel::default()),
        ..Default::default()
    };
    let result = new_moderator(g).review(&content, &cc).unwrap();
    assert_ne!(result.action, Action::Block, "trusted defeats spam");
}

// test_review_trace_included_test.go
#[test]
fn test_review_trace_included() {
    let g = Graph::new("test:trace");
    add_verified(&g);
    let mut cc = verified_cc("");
    cc.channel = Some(Channel::default());
    let result = new_moderator(g).review(&hello(), &cc).unwrap();
    assert!(!result.trace.is_empty());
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

// Action 문자열 값(Go `Action` 상수).
#[test]
fn test_action_strings() {
    assert_eq!(Action::Allow.to_string(), "allow");
    assert_eq!(Action::Flag.to_string(), "flag");
    assert_eq!(Action::Block.to_string(), "block");
}
