//! TTL 기반 key-value 캐시(Go `cache` 패키지). 백엔드는 [`init`]으로 주입하는
//! [`CacheModel`](memory, redis 등 DB가 아닌 것)이다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::{Func, FuncEntry, Registry};

mod cache_model;
mod default_model;
mod delete;
mod delete_request;
mod delete_response;
mod get;
mod get_request;
mod get_response;
mod memory_cache;
mod memory_entry;
mod new_memory_cache;
mod require_model;
mod set;
mod set_request;
mod set_response;

pub use cache_model::CacheModel;
pub use default_model::init;
pub use delete::delete;
pub use delete_request::DeleteRequest;
pub use delete_response::DeleteResponse;
pub use get::get;
pub use get_request::GetRequest;
pub use get_response::GetResponse;
pub use new_memory_cache::new_memory_cache;
pub use set::set;
pub use set_request::SetRequest;
pub use set_response::SetResponse;

#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`).
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
        (
            "Set",
            FuncEntry {
                func: Func::Do(set),
                usage: "
in:
  key: string
  value: string
  ttl: int64
",
            },
        ),
        (
            "Get",
            FuncEntry {
                func: Func::Do(get),
                usage: "
in:
  key: string
out:
  value: string
",
            },
        ),
        (
            "Delete",
            FuncEntry {
                func: Func::Do(delete),
                usage: "
in:
  key: string
",
            },
        ),
    ]))
});
