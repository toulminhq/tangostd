use std::any::Any;
use std::rc::Rc;

use crate::internal::{nil, AnyMap};

/// 요청마다 바뀌는 기능 플래그 사실(Go `UserContext`). `user`(Go `any`)의 nil은 `()`다.
#[derive(Clone)]
pub struct UserContext {
    pub user: Rc<dyn Any>,
    pub id: String,
    pub region: String,
    pub attributes: AnyMap,
}

impl Default for UserContext {
    fn default() -> Self {
        UserContext {
            user: nil(),
            id: String::new(),
            region: String::new(),
            attributes: AnyMap::new(),
        }
    }
}
