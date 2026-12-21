//! 업무 흐름은 tangbiz/tangdown/bizdemo/Approve.tangdown.md에 선언한다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::{Func, FuncEntry, Registry};

mod approver_spec;
mod approver_spec_name;
mod budget;
mod num_arg;
mod org_tree;
mod rule_has_approval_role;
mod rule_is_above_level;
mod rule_is_budget_frozen;
mod rule_is_direct_manager;
mod rule_is_small_amount;
mod rule_is_under_budget;
mod rule_is_urgent;
mod threshold_spec;
mod threshold_spec_name;

pub use approver_spec::ApproverSpec;
pub use budget::Budget;
pub use org_tree::OrgTree;
pub use rule_has_approval_role::has_approval_role;
pub use rule_is_above_level::is_above_level;
pub use rule_is_budget_frozen::is_budget_frozen;
pub use rule_is_direct_manager::is_direct_manager;
pub use rule_is_small_amount::is_small_amount;
pub use rule_is_under_budget::is_under_budget;
pub use rule_is_urgent::is_urgent;
pub use threshold_spec::ThresholdSpec;

#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`). role·level은 `ApproverSpec`,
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
