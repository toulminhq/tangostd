//! 콘텐츠 모더레이션 rule과 판정(Go `moderate` 패키지). `Moderator::review`가 콘텐츠와 사실을
//! 정해진 ctx 키(`body`, `author`, `channel`, `metadata` …)에 넣고 그래프를 평가해 allow·flag·block을
//! 낸다. Rust 경로는 map만 걸으므로 `author`·`channel`은 Go 필드 이름을 키로 한 map이다
//! (`InSpec{path: ["author", "Verified"]}`).
//!
//! 규칙 오류(입력 없음·형 틀림·nil)는 Go처럼 verdict -1이고 증거는 `Box<dyn Error>`다
//! (`evidence.downcast_ref::<Box<dyn Error>>()`). classifier 입력은 `Rc<dyn Classifier>`다.
//! net/http 미들웨어(Go `Guard`, `ExtractFunc`)는 옮기지 않았다.

// 규약대로 rule 서명을 풀어 쓰므로(`Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>`) 끈다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use toulmin::{Func, FuncEntry, Registry};

mod action;
mod arg_num;
mod author;
mod build_moderate_context;
mod channel;
mod classifier;
mod classifier_spec;
mod classifier_spec_name;
mod classify;
mod content;
mod content_context;
mod min_posts_spec;
mod min_posts_spec_name;
mod moderator;
mod moderator_review;
mod new_moderator;
mod review_result;
mod rule_contains_hate_speech;
mod rule_contains_nsfw;
mod rule_contains_spam;
mod rule_has_min_posts;
mod rule_is_adult_channel;
mod rule_is_educational;
mod rule_is_news_context;
mod rule_is_trusted_user;
mod rule_is_verified_user;
mod spec_of;
mod trust_score_spec;
mod trust_score_spec_name;

pub use action::Action;
pub use author::Author;
pub use channel::Channel;
pub use classifier::Classifier;
pub use classifier_spec::ClassifierSpec;
pub use content::Content;
pub use content_context::ContentContext;
pub use min_posts_spec::MinPostsSpec;
pub use moderator::Moderator;
pub use new_moderator::new_moderator;
pub use review_result::ReviewResult;
pub use rule_contains_hate_speech::contains_hate_speech;
pub use rule_contains_nsfw::contains_nsfw;
pub use rule_contains_spam::contains_spam;
pub use rule_has_min_posts::has_min_posts;
pub use rule_is_adult_channel::is_adult_channel;
pub use rule_is_educational::is_educational;
pub use rule_is_news_context::is_news_context;
pub use rule_is_trusted_user::is_trusted_user;
pub use rule_is_verified_user::is_verified_user;
pub use trust_score_spec::TrustScoreSpec;

#[cfg(test)]
mod tests;

/// TANGO 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`). 기준 입력(classifier, min-score,
/// min-posts)은 `ClassifierSpec`·`TrustScoreSpec`·`MinPostsSpec`으로도 받는다.
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
        (
            "IsVerifiedUser",
            FuncEntry {
                func: Func::Rule(is_verified_user),
                usage: "
in:
  verified: bool
",
            },
        ),
        (
            "IsTrustedUser",
            FuncEntry {
                func: Func::Rule(is_trusted_user),
                usage: "
in:
  trust-score: float64
  min-score: float64
",
            },
        ),
        (
            "ContainsHateSpeech",
            FuncEntry {
                func: Func::Rule(contains_hate_speech),
                usage: "
in:
  body: string
  classifier: Classifier
",
            },
        ),
        (
            "ContainsSpam",
            FuncEntry {
                func: Func::Rule(contains_spam),
                usage: "
in:
  body: string
  classifier: Classifier
",
            },
        ),
        (
            "ContainsNSFW",
            FuncEntry {
                func: Func::Rule(contains_nsfw),
                usage: "
in:
  body: string
  classifier: Classifier
",
            },
        ),
        (
            "IsNewsContext",
            FuncEntry {
                func: Func::Rule(is_news_context),
                usage: "
in:
  channel-type: string
",
            },
        ),
        (
            "IsEducational",
            FuncEntry {
                func: Func::Rule(is_educational),
                usage: "
in:
  channel-type: string
",
            },
        ),
        (
            "IsAdultChannel",
            FuncEntry {
                func: Func::Rule(is_adult_channel),
                usage: "
in:
  age-gated: bool
",
            },
        ),
        (
            "HasMinPosts",
            FuncEntry {
                func: Func::Rule(has_min_posts),
                usage: "
in:
  post-count: int64
  min-posts: int64
",
            },
        ),
    ]))
});
