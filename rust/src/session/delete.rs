use std::error::Error;
use std::rc::Rc;

use tangine::{arg, Context, Spec};

use super::require_model::require_model;

/// do: 패키지 모델에서 key를 지운다(Go `Delete`). 없는 key는 오류가 아니다. 입력이 없거나
/// 형이 틀리면, 모델이 실패하면, `init` 전이면 오류다.
pub fn delete(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let key: String = arg(ctx, specs, "key")?;
    let model = require_model()?;
    model.delete(&key)
}
