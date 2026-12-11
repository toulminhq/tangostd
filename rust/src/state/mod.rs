//! 상태 전이 판정(Go `state` 패키지). 전이 하나가 toulmin 그래프 하나이고, 예외는 반박
//! 간선이다. [`Machine`]이 전이를 등록·판정하고 Mermaid 그림을 만든다.
//!
//! rule의 입력 오류 근거(evidence)는 `Box<dyn Error>`를 담은 `Rc<dyn Any>`다.

// 규약대로 rule 서명을 풀어 쓰므로(`Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>`) 끈다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use toulmin::{Func, FuncEntry, Registry};

mod build_state_context;
mod diagram;
mod expiry_spec;
mod expiry_spec_name;
mod machine;
mod machine_add;
mod machine_can;
mod machine_can_trace;
mod new_machine;
mod owner_spec;
mod owner_spec_name;
mod rule_is_current_state;
mod rule_is_expired;
mod rule_is_owner;
mod scalar_arg;
mod scalar_form;
mod trace_result;
mod transition;
mod transition_context;
mod transition_request;

pub use expiry_spec::ExpirySpec;
pub use machine::Machine;
pub use new_machine::new_machine;
pub use owner_spec::OwnerSpec;
pub use rule_is_current_state::is_current_state;
pub use rule_is_expired::is_expired;
pub use rule_is_owner::is_owner;
pub use trace_result::TraceResult;
pub use transition_context::TransitionContext;
pub use transition_request::TransitionRequest;

#[cfg(test)]
mod tests;

/// TANGO 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`). 기준 입력 expires-at은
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
