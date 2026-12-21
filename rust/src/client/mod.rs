//! 요청한 클라이언트(IP, User-Agent)를 세션·보안 활동 기록용으로 묘사한다(Go `client` 패키지).

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::{Func, FuncEntry, Registry};

mod browser_of;
mod describe;
mod device_of;
mod os_of;
mod truncate_utf8;

pub use describe::describe;

#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`).
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([(
        "Describe",
        FuncEntry {
            func: Func::Do(describe),
            usage: "
in:
  ip: string
  user-agent: string
out:
  info: map[string]any
",
        },
    )]))
});
