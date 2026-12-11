use std::error::Error;
use std::io::Read;
use std::rc::Rc;

use toulmin::{arg, specs_set, Context, Spec};

use super::require_model::require_model;
use super::wrap_not_found::wrap_not_found;

/// 파일 내려받기 do(Go `Download`): [`init`](super::init)의 모델에서 key를 읽어 내용을 문자열로
/// "body" 출력에 쓴다. 없는 파일은 백엔드 오류를 감싼 404 `ServiceError`(code `not_found`)이고,
/// 다른 입출력 실패는 백엔드 오류 그대로다. `init` 전이면 오류다.
///
/// Go `string(data)`는 UTF-8이 아닌 바이트도 그대로 담지만, Rust `String`은 그럴 수 없어
/// 잘못된 바이트를 U+FFFD로 바꾼다.
pub fn download(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let key: String = arg(ctx, specs, "key")?;
    let model = require_model()?;
    let mut rc = model.download(&key).map_err(wrap_not_found)?;
    let mut data = Vec::new();
    rc.read_to_end(&mut data)?;
    specs_set(
        ctx,
        specs,
        "body",
        Rc::new(String::from_utf8_lossy(&data).into_owned()),
    )
}
