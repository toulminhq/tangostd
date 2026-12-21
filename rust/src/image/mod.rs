//! 이미지 do: 썸네일, OG 이미지(Go `image` 패키지). 디코딩·크롭·인코딩은 `image` 크레이트
//! (Go disintegration/imaging 대응).

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::{Func, FuncEntry, Registry};

mod decode_bounded;
mod og_image;
mod thumbnail;

pub use og_image::og_image;
pub use thumbnail::thumbnail;

#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`).
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
        (
            "Thumbnail",
            FuncEntry {
                func: Func::Do(thumbnail),
                usage: "
in:
  data: \"[]byte\"
out:
  data: \"[]byte\"
",
            },
        ),
        (
            "OgImage",
            FuncEntry {
                func: Func::Do(og_image),
                usage: "
in:
  data: \"[]byte\"
out:
  data: \"[]byte\"
",
            },
        ),
    ]))
});
