//! 로그 속성에서 민감한 값을 가린다(Go `redact` 패키지).

// 규약대로 replace_attr의 콜백 서명을 풀어 쓰므로 끈다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::Registry;

mod default_keys;
mod replace_attr;

pub use default_keys::DEFAULT_KEYS;
pub use replace_attr::{replace_attr, REDACTED};

#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`). rule·do 함수가 없다.
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| Registry(BTreeMap::new()));
