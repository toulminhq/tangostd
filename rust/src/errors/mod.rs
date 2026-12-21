//! 서비스 오류 형(`ServiceError`)과 TANGDOWN 거절 do `Response`(Go `errors` 패키지).

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::{Func, FuncEntry, Registry};

mod new;
mod response;
mod service_error;
mod with_details;
mod wrap;

pub use new::new;
pub use response::response;
pub use service_error::ServiceError;
pub use with_details::with_details;
pub use wrap::wrap;

#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`).
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([(
        "Response",
        FuncEntry {
            func: Func::Do(response),
            usage: "
in:
  code: int64
  message: string
",
        },
    )]))
});
