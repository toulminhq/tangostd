//! 파일 저장 do: 올리기, 내려받기, 지우기(Go `file` 패키지). 백엔드는 [`init`]으로 주입하는
//! [`FileModel`](로컬 파일 시스템 [`new_local_file`], S3 [`new_s3_file`])이다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::{Func, FuncEntry, Registry};

mod default_model;
mod delete;
mod download;
mod file_model;
mod is_not_found;
mod local_file;
mod new_local_file;
mod new_s3_file;
mod open_local_root;
mod require_model;
mod s3_file;
mod upload;
mod wrap_not_found;

pub use default_model::init;
pub use delete::delete;
pub use download::download;
pub use file_model::FileModel;
pub use new_local_file::new_local_file;
pub use new_s3_file::new_s3_file;
pub use upload::upload;

#[cfg(test)]
pub(crate) mod fake_http_test;
#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`).
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
        (
            "Upload",
            FuncEntry {
                func: Func::Do(upload),
                usage: "
in:
  key: string
  body: string
out:
  key: string
",
            },
        ),
        (
            "Download",
            FuncEntry {
                func: Func::Do(download),
                usage: "
in:
  key: string
out:
  body: string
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
