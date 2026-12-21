//! 환경 변수를 읽는 얇은 감싸개(Go `config` 패키지).

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::Registry;

mod get;
mod must_get;

pub use get::get;
pub use must_get::must_get;

#[cfg(test)]
mod tests;

/// 비어 있다(Go `Funcs`): `get`과 `must_get`은 손으로 쓴 부팅 코드가 프로세스 환경 변수를 읽는
/// 데 쓴다. 기반 설정은 워크플로 입력이 아니라 TANGDOWN 문서에 열지 않는다.
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| Registry(BTreeMap::new()));
