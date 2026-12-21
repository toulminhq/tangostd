//! 업무 흐름은 tangbiz/tangdown/bizdemo/Moderate.tangdown.md에 선언한다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::{Func, FuncEntry, Registry};

mod arg_num;
mod author;
mod channel;
mod classifier;
mod classifier_spec;
mod classifier_spec_name;
mod classify;
mod min_posts_spec;
mod min_posts_spec_name;
mod rule_has_min_posts;
mod rule_is_adult_channel;
mod rule_is_educational;
mod rule_is_news_context;
mod rule_is_trusted_user;
mod rule_is_verified_user;
mod spec_of;
mod trust_score_spec;
mod trust_score_spec_name;

pub use author::Author;
pub use channel::Channel;
pub use classifier::Classifier;
pub use classifier_spec::ClassifierSpec;
pub use min_posts_spec::MinPostsSpec;
pub use rule_has_min_posts::has_min_posts;
pub use rule_is_adult_channel::is_adult_channel;
pub use rule_is_educational::is_educational;
pub use rule_is_news_context::is_news_context;
pub use rule_is_trusted_user::is_trusted_user;
pub use rule_is_verified_user::is_verified_user;
pub use trust_score_spec::TrustScoreSpec;

mod classification_exceeds;
pub use classification_exceeds::classification_exceeds;
#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`). 기준 입력(classifier, min-score,
/// min-posts)은 `ClassifierSpec`·`TrustScoreSpec`·`MinPostsSpec`으로도 받는다.
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
        (
            "ClassificationExceeds",
            FuncEntry {
                func: Func::Rule(classification_exceeds),
                usage: r#"
in:
  category: string
  threshold: float64
  body: string
  classifier: Classifier
"#,
            },
        ),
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
