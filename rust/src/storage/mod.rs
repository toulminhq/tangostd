//! S3 호환 스토리지(AWS S3, MinIO 등) do: 올리기, 지우기, 서명 URL(Go `storage` 패키지).
//! 기본 모델 없이 호출마다 입력(endpoint·region)으로 rust-s3 버킷을 새로 만든다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::{Func, FuncEntry, Registry};

mod delete_file;
mod is_not_found;
mod new_s3_client;
mod presign_url;
mod upload_file;

pub use delete_file::delete_file;
pub use presign_url::presign_url;
pub use upload_file::upload_file;

#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`).
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
        (
            "UploadFile",
            FuncEntry {
                func: Func::Do(upload_file),
                usage: "
in:
  bucket: string
  key: string
  data: \"[]byte\"
  content-type: string
  endpoint: string
  region: string
out:
  url: string
",
            },
        ),
        (
            "DeleteFile",
            FuncEntry {
                func: Func::Do(delete_file),
                usage: "
in:
  bucket: string
  key: string
  endpoint: string
  region: string
",
            },
        ),
        (
            "PresignURL",
            FuncEntry {
                func: Func::Do(presign_url),
                usage: "
in:
  bucket: string
  key: string
  expires-in: int64
  endpoint: string
  region: string
out:
  url: string
",
            },
        ),
    ]))
});
