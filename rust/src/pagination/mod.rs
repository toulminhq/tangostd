//! 목록 응답을 감싸는 제네릭 형(Go `pagination` 패키지): 오프셋 기반 `Page`, 커서 기반 `Cursor`.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::Registry;

mod cursor;
mod page;

pub use cursor::Cursor;
pub use page::Page;

#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`). rule·do 함수가 없다.
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| Registry(BTreeMap::new()));
