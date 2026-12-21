//! 업무 흐름은 tangbiz/tangdown/bizdemo/Feature.tangdown.md에 선언한다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::{Func, FuncEntry, Registry};

mod arg_num;
mod attribute_spec;
mod attribute_spec_name;
mod hash_percentage;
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

pub use attribute_spec::AttributeSpec;
pub use percentage_spec::PercentageSpec;
pub use region_spec::RegionSpec;
pub use rule_has_attribute::has_attribute;
pub use rule_is_beta_user::is_beta_user;
pub use rule_is_internal_staff::is_internal_staff;
pub use rule_is_legacy_browser::is_legacy_browser;
pub use rule_is_region::is_region;
pub use rule_is_user_in_percentage::is_user_in_percentage;

#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`). 기준 입력(region, key/value,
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
