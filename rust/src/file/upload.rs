use std::error::Error;
use std::rc::Rc;

use tangine::{arg, specs_set, Context, Spec};

use super::require_model::require_model;

/// 파일 올리기 do(Go `Upload`): body를 [`init`](super::init)의 모델에 key로 저장하고 key를
/// "key" 출력에 쓴다. 입력이 없거나 저장이 실패하면, `init` 전이면 오류다.
pub fn upload(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let key: String = arg(ctx, specs, "key")?;
    let body: String = arg(ctx, specs, "body")?;
    let model = require_model()?;
    model.upload(&key, &mut body.as_bytes())?;
    specs_set(ctx, specs, "key", Rc::new(key))
}
