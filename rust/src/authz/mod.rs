//! OPA(Open Policy Agent) 정책 기반 인가 검사(Go `authz` 패키지). Rego 평가는 `regorus`
//! 크레이트(Go open-policy-agent/opa 대응)가 한다.
//!
//! 앱 시작 때 [`init`]으로 정책과 [`OwnershipMapping`] 목록을 전역에 두고, 업무 단계마다
//! rule [`check`]로 판정한다. 거부·평가 실패의 근거(evidence)는 `Box<dyn Error>`를 담은
//! `Rc<dyn Any>`다.

// 규약대로 rule 서명을 풀어 쓰므로(`Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>`) 끈다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use toulmin::{Func, FuncEntry, Registry};

mod authz_graph;
mod check;
mod check_input;
mod denial_reason;
mod init;
mod ownership_mapping;
mod ownerships;
mod rule_authz_disabled;
mod rule_deny_by_default;
mod rule_policy_allows;

pub use check::check;
pub use init::init;
pub use ownership_mapping::OwnershipMapping;
pub use ownerships::ownerships;

#[cfg(test)]
mod tests;

/// TANGO 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`).
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([(
        "Check",
        FuncEntry {
            func: Func::Rule(check),
            usage: "
in:
  action: string
  resource: string
  resource-id: string
  claim: any
  owners: map[string]map[string]any
",
        },
    )]))
});
