use super::{Author, Channel};
use crate::internal::AnyMap;

/// 요청마다 바뀌는 모더레이션 사실(Go `ContentContext`). Go nil 포인터는 `None`이다.
#[derive(Clone, Default)]
pub struct ContentContext {
    pub author: Option<Author>,
    pub channel: Option<Channel>,
    pub metadata: AnyMap,
}
