//! 응답 do: 워크플로가 맥락["response"]에 HTTP 응답(JSON, 204, 리다이렉트, 파일, 헤더, 쿠키)을
//! 짓는다(Go `response` 패키지). 호스트는 [`from`]으로 읽는다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::{Func, FuncEntry, Registry};

mod add_cookie;
mod clear_cookie;
mod content_type_of;
mod cookie;
mod ctx_key;
mod file;
mod file_data;
mod from;
mod has_dot_dot;
mod header;
mod is_redirect_status;
mod json;
mod json_status;
mod kind;
mod no_content;
mod opt_bool;
mod opt_strings;
mod parse_same_site;
mod read_cookie;
mod read_file_data;
mod redirect;
mod set_kind;
mod value;

pub use clear_cookie::clear_cookie;
pub use cookie::cookie;
pub use ctx_key::CTX_KEY;
pub use file::file;
pub use file_data::FileData;
pub use from::from;
pub use header::header;
pub use json::json;
pub use json_status::json_status;
pub use kind::Kind;
pub use no_content::no_content;
pub use redirect::redirect;
pub use value::{Cookie, SameSite, Value};

#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`). JSON은 아무 입력 이름이나
/// 받는다(`in:` 와일드카드): 그 입력들이 응답 필드다.
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
        (
            "ClearCookie",
            FuncEntry {
                func: Func::Do(clear_cookie),
                usage: "
in:
  name: string
  path: string
  domain: string
",
            },
        ),
        (
            "Cookie",
            FuncEntry {
                func: Func::Do(cookie),
                usage: "
in:
  name: string
  value: string
  max-age: int64
  path: string
  domain: string
  secure: bool
  http-only: bool
  same-site: string
",
            },
        ),
        (
            "File",
            FuncEntry {
                func: Func::Do(file),
                usage: "
in:
  path: string
  content: string
  filename: string
  content-type: string
  disposition: string
",
            },
        ),
        (
            "Header",
            FuncEntry {
                func: Func::Do(header),
                usage: "
in:
  name: string
  value: string
",
            },
        ),
        (
            "JSON",
            FuncEntry {
                func: Func::Do(json),
                usage: "
in:
  \"*\": any
",
            },
        ),
        (
            "JSONStatus",
            FuncEntry {
                func: Func::Do(json_status),
                usage: "
in:
  status: int64
  body: map[string]any
",
            },
        ),
        (
            "NoContent",
            FuncEntry {
                func: Func::Do(no_content),
                usage: "",
            },
        ),
        (
            "Redirect",
            FuncEntry {
                func: Func::Do(redirect),
                usage: "
in:
  location: string
  status: int64
",
            },
        ),
    ]))
});
