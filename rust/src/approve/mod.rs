//! 여러 단계 결재 rule과 흐름(Go `approve` 패키지). 각 단계는 toulmin 그래프이고 예외는
//! 반박 간선이다. `Flow::evaluate`가 요청과 단계 사실을 정해진 ctx 키(`amount`, `budget`,
//! `approverRole`, `requestMetadata` …)에 넣고, 규칙은 `InSpec` 경로로 읽는다.
//!
//! 규칙 오류(입력 없음·형 틀림·nil)는 Go처럼 verdict -1이고 증거는 `Box<dyn Error>`다
//! (`evidence.downcast_ref::<Box<dyn Error>>()`). `budget` 입력은 `Budget` 값, `org-tree`
//! 입력은 `Rc<dyn OrgTree>`다.

// 규약대로 rule 서명을 풀어 쓰므로(`Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>`) 끈다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use toulmin::{Func, FuncEntry, Registry};

mod approval_context;
mod approval_request;
mod approver_spec;
mod approver_spec_name;
mod budget;
mod build_approve_context;
mod flow;
mod flow_add_step;
mod flow_evaluate;
mod flow_result;
mod new_flow;
mod num_arg;
mod org_tree;
mod rule_has_approval_role;
mod rule_is_above_level;
mod rule_is_budget_frozen;
mod rule_is_ceo_override;
mod rule_is_direct_manager;
mod rule_is_small_amount;
mod rule_is_under_budget;
mod rule_is_urgent;
mod step;
mod step_context_func;
mod step_result;
mod threshold_spec;
mod threshold_spec_name;

pub use approval_context::ApprovalContext;
pub use approval_request::ApprovalRequest;
pub use approver_spec::ApproverSpec;
pub use budget::Budget;
pub use flow::Flow;
pub use flow_result::FlowResult;
pub use new_flow::new_flow;
pub use org_tree::OrgTree;
pub use rule_has_approval_role::has_approval_role;
pub use rule_is_above_level::is_above_level;
pub use rule_is_budget_frozen::is_budget_frozen;
pub use rule_is_ceo_override::is_ceo_override;
pub use rule_is_direct_manager::is_direct_manager;
pub use rule_is_small_amount::is_small_amount;
pub use rule_is_under_budget::is_under_budget;
pub use rule_is_urgent::is_urgent;
pub use step::Step;
pub use step_context_func::StepContextFunc;
pub use step_result::StepResult;
pub use threshold_spec::ThresholdSpec;

#[cfg(test)]
mod tests;

/// TANGO 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`). role·level은 `ApproverSpec`,
/// max는 `ThresholdSpec`이 붙었으면 그것에서도 받는다.
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
        (
            "HasApprovalRole",
            FuncEntry {
                func: Func::Rule(has_approval_role),
                usage: "
in:
  approver-role: string
  role: string
",
            },
        ),
        (
            "IsAboveLevel",
            FuncEntry {
                func: Func::Rule(is_above_level),
                usage: "
in:
  approver-level: int64
  level: int64
",
            },
        ),
        (
            "IsBudgetFrozen",
            FuncEntry {
                func: Func::Rule(is_budget_frozen),
                usage: "
in:
  budget: \"*Budget\"
",
            },
        ),
        (
            "IsCEOOverride",
            FuncEntry {
                func: Func::Rule(is_ceo_override),
                usage: "
in:
  approver-role: string
",
            },
        ),
        (
            "IsDirectManager",
            FuncEntry {
                func: Func::Rule(is_direct_manager),
                usage: "
in:
  org-tree: OrgTree
  approver-id: string
  requester-id: string
",
            },
        ),
        (
            "IsSmallAmount",
            FuncEntry {
                func: Func::Rule(is_small_amount),
                usage: "
in:
  amount: float64
  max: float64
",
            },
        ),
        (
            "IsUnderBudget",
            FuncEntry {
                func: Func::Rule(is_under_budget),
                usage: "
in:
  amount: float64
  budget: \"*Budget\"
",
            },
        ),
        (
            "IsUrgent",
            FuncEntry {
                func: Func::Rule(is_urgent),
                usage: "
in:
  request-metadata: map[string]any
",
            },
        ),
    ]))
});
