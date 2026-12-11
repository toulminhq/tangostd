use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, Context, Spec};

use super::require_model::require_model;

/// 파일 지우기 do(Go `Delete`): [`init`](super::init)의 모델에서 key를 지운다. 이미 없는 파일은
/// 성공이다(어느 쪽이든 HTTP 204). 입력이 없거나 다른 저장 실패면, `init` 전이면 오류다.
pub fn delete(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let key: String = arg(ctx, specs, "key")?;
    let model = require_model()?;
    model.delete(&key)
}
