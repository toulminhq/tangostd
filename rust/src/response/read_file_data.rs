use std::error::Error;
use std::path::Path;
use std::rc::Rc;

use tangine::{specs_get, Context, Spec};

use super::content_type_of::content_type_of;
use super::has_dot_dot::has_dot_dot;
use super::opt_strings::opt_strings;
use super::FileData;

/// File의 입력을 기본값과 함께 [`FileData`]로 읽는다: path나 content(정확히 하나), filename(기본:
/// path의 끝 이름), content-type(기본: `content_type_of(filename)`), disposition("attachment"
/// 기본, 또는 "inline"). ".." 요소가 있는 path는 오류라서 요청 데이터로 지은 경로가 제 폴더를
/// 벗어나지 못한다.
pub(super) fn read_file_data(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<FileData, Box<dyn Error>> {
    let [path, content, filename, content_type, disposition] = opt_strings(
        ctx,
        specs,
        ["path", "content", "filename", "content-type", "disposition"],
    )?;
    let has_content = specs_get(ctx, specs, "content").is_some();
    let mut f = FileData {
        path,
        filename,
        content_type,
        disposition,
        ..Default::default()
    };
    if f.path.is_empty() != has_content {
        return Err("response: File: give exactly one of path and content".into());
    }
    if has_dot_dot(&f.path) {
        return Err(format!("response: File: path {:?} has a \"..\" element", f.path).into());
    }
    if has_content {
        f.content = content.into_bytes();
    } else if f.filename.is_empty() {
        f.filename = Path::new(&f.path)
            .file_name()
            .map(|n| n.to_string_lossy().into_owned())
            .unwrap_or_else(|| f.path.clone());
    }
    if f.content_type.is_empty() {
        f.content_type = content_type_of(&f.filename).to_string();
    }
    if f.disposition.is_empty() {
        f.disposition = "attachment".into();
    }
    if f.disposition != "attachment" && f.disposition != "inline" {
        return Err(format!(
            "response: File: disposition {:?} is not attachment or inline",
            f.disposition
        )
        .into());
    }
    Ok(f)
}
