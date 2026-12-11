use std::any::Any;
use std::rc::Rc;

use super::{Budget, OrgTree};
use crate::internal::{nil, AnyMap};

/// 단계마다 바뀌는 결재 사실(Go `ApprovalContext`). Go의 nil 포인터·인터페이스는 `None`,
/// `Approver`(Go `any`)의 nil은 `()`다.
#[derive(Clone)]
pub struct ApprovalContext {
    pub approver: Rc<dyn Any>,
    pub approver_id: String,
    pub approver_role: String,
    pub approver_level: i64,
    pub budget: Option<Budget>,
    pub org_tree: Option<Rc<dyn OrgTree>>,
    pub metadata: AnyMap,
}

impl Default for ApprovalContext {
    fn default() -> Self {
        ApprovalContext {
            approver: nil(),
            approver_id: String::new(),
            approver_role: String::new(),
            approver_level: 0,
            budget: None,
            org_tree: None,
            metadata: AnyMap::new(),
        }
    }
}
