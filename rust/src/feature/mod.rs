//! 기능 플래그 rule과 등록부(Go `feature` 패키지). `Flags`가 기능 이름마다 그래프를 두고,
//! `is_enabled`·`list`·`evaluate_trace`가 사용자 사실을 정해진 ctx 키(`featureName`, `user`, `id`,
//! `region`, `attributes`)에 넣어 평가한다.
//!
//! 규칙 오류(입력 없음·형 틀림·nil)는 Go처럼 verdict -1이고 증거는 `Box<dyn Error>`다
//! (`evidence.downcast_ref::<Box<dyn Error>>()`). net/http 미들웨어(Go `Inject`, `Require`,
//! `ActiveFeatures`, `ContextFunc`)는 옮기지 않았다.

// 규약대로 rule 서명을 풀어 쓰므로(`Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>`) 끈다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use toulmin::{Func, FuncEntry, Registry};

mod arg_num;
mod attribute_spec;
mod attribute_spec_name;
mod build_feature_context;
mod feature_result;
mod flags;
mod flags_evaluate_trace;
mod flags_is_enabled;
mod flags_list;
mod flags_register;
mod hash_percentage;
mod new_flags;
mod percentage_spec;
mod percentage_spec_name;
mod region_spec;
mod region_spec_name;
mod rule_has_attribute;
mod rule_is_beta_user;
mod rule_is_internal_staff;
mod rule_is_legacy_browser;
mod rule_is_region;
mod rule_is_user_in_percentage;
mod same_attr;
mod spec_of;
mod user_context;

pub use attribute_spec::AttributeSpec;
pub use feature_result::FeatureResult;
pub use flags::Flags;
pub use new_flags::new_flags;
pub use percentage_spec::PercentageSpec;
pub use region_spec::RegionSpec;
pub use rule_has_attribute::has_attribute;
pub use rule_is_beta_user::is_beta_user;
pub use rule_is_internal_staff::is_internal_staff;
pub use rule_is_legacy_browser::is_legacy_browser;
pub use rule_is_region::is_region;
pub use rule_is_user_in_percentage::is_user_in_percentage;
pub use user_context::UserContext;

#[cfg(test)]
mod tests;

/// TANGO 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`). 기준 입력(region, key/value,
/// percentage)은 `RegionSpec`·`AttributeSpec`·`PercentageSpec`으로도 받는다.
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
        (
            "IsBetaUser",
            FuncEntry {
                func: Func::Rule(is_beta_user),
                usage: "
in:
  beta: bool
",
            },
        ),
        (
            "IsInternalStaff",
            FuncEntry {
                func: Func::Rule(is_internal_staff),
                usage: "
in:
  internal: bool
",
            },
        ),
        (
            "IsRegion",
            FuncEntry {
                func: Func::Rule(is_region),
                usage: "
in:
  user-region: string
  region: string
",
            },
        ),
        (
            "HasAttribute",
            FuncEntry {
                func: Func::Rule(has_attribute),
                usage: "
in:
  attributes: map[string]any
  key: string
  value: any
",
            },
        ),
        (
            "IsLegacyBrowser",
            FuncEntry {
                func: Func::Rule(is_legacy_browser),
                usage: "
in:
  legacy-browser: bool
",
            },
        ),
        (
            "IsUserInPercentage",
            FuncEntry {
                func: Func::Rule(is_user_in_percentage),
                usage: "
in:
  user-id: string
  percentage: float64
",
            },
        ),
    ]))
});
