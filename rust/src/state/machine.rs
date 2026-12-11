use std::collections::HashMap;

use super::transition::Transition;

/// 상태 전이 그래프를 관리한다(Go `Machine`). [`new_machine`](super::new_machine)으로 만든다.
pub struct Machine {
    /// 키: `"from:event"`.
    pub(super) transitions: HashMap<String, Transition>,
    /// Mermaid용 등록 순서.
    pub(super) order: Vec<String>,
}
