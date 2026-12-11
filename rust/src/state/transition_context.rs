use std::any::Any;
use std::rc::Rc;

use crate::internal::AnyMap;

/// 전이 판정에 쓰는 요청별 사실(Go `TransitionContext`). Go `any`의 nil은 `Rc::new(())`.
#[derive(Clone)]
pub struct TransitionContext {
    pub current_state: String,
    pub user: Rc<dyn Any>,
    pub resource: Rc<dyn Any>,
    pub metadata: AnyMap,
    pub user_id: String,
    pub resource_owner_id: String,
}
