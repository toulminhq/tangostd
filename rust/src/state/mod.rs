//! 업무 흐름은 tangbiz/tangdown/bizdemo/State.tangdown.md에 선언한다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::{Func, FuncEntry, Registry};

mod expiry_spec;
mod expiry_spec_name;
mod owner_spec;
mod owner_spec_name;
mod rule_is_current_state;
mod rule_is_expired;
mod rule_is_owner;
mod scalar_arg;
mod scalar_form;

pub use expiry_spec::ExpirySpec;
pub use owner_spec::OwnerSpec;
pub use rule_is_current_state::is_current_state;
pub use rule_is_expired::is_expired;
pub use rule_is_owner::is_owner;

#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`). 기준 입력 expires-at은
/// 형 있는 Spec [`ExpirySpec`]으로도 받는다. [`is_current_state`]·[`is_owner`]가 견주는
/// 상태·ID는 문자열이나 수이고 값으로 같다(`5i64` = `"5"` = JSON 수 5).
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
        (
            "IsCurrentState",
            FuncEntry {
                func: Func::Rule(is_current_state),
                usage: "
in:
  from: any
  current-state: any
",
            },
        ),
        (
            "IsExpired",
            FuncEntry {
                func: Func::Rule(is_expired),
                usage: "
in:
  expires-at: time.Time
",
            },
        ),
        (
            "IsOwner",
            FuncEntry {
                func: Func::Rule(is_owner),
                usage: "
in:
  user-id: any
  resource-owner-id: any
",
            },
        ),
    ]))
});
