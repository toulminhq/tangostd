use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, Spec};

use super::read_file_data::read_file_data;
use super::set_kind::set_kind;
use super::{Kind, Value};

/// 파일로 답하는 do(Go `File`; `Kind::File`, status 0 = OpenAPI 성공 상태):
///
/// ```text
/// {key: 맥락["doc"]["key"]} 로 `file`.`Download` 해서 {body: 맥락["data"]} 에 쓴다
/// {content: 맥락["data"], filename: 맥락["doc"]["name"]} 로 `response`.`File` 한다
/// ```
///
/// 입력(모두 string, 선택): path(호스트가 내보내는 로컬 파일)나 content(바이트, 예: file
/// Download의 body) — 정확히 하나; filename(기본: path의 끝 이름), content-type(기본: filename
/// 확장자로, 없으면 application/octet-stream), disposition("attachment" 기본 또는 "inline").
/// [`FileData`](super::FileData) 참고.
pub fn file(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let f = read_file_data(ctx, specs)?;
    set_kind(
        ctx,
        Value {
            kind: Kind::File,
            file: f,
            ..Default::default()
        },
    );
    Ok(())
}
