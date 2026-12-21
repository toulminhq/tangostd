//! 텍스트 do: slug 만들기, HTML 정리, 자르기(Go `text` 패키지).

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::{Func, FuncEntry, Registry};

mod generate_slug;
mod sanitize_html;
mod truncate_text;

pub use generate_slug::generate_slug;
pub use sanitize_html::sanitize_html;
pub use truncate_text::truncate_text;

#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`).
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
        (
            "GenerateSlug",
            FuncEntry {
                func: Func::Do(generate_slug),
                usage: "
in:
  text: string
out:
  slug: string
",
            },
        ),
        (
            "SanitizeHTML",
            FuncEntry {
                func: Func::Do(sanitize_html),
                usage: "
in:
  html: string
out:
  sanitized: string
",
            },
        ),
        (
            "TruncateText",
            FuncEntry {
                func: Func::Do(truncate_text),
                usage: "
in:
  text: string
  max-length: int64
  suffix: string
out:
  truncated: string
",
            },
        ),
    ]))
});
