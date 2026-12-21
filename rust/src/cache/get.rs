use std::error::Error;
use std::rc::Rc;

use tangine::{arg, specs_set, Context, Spec};

use super::require_model::require_model;

/// do: 패키지 모델에서 key를 읽어 저장된 문자열을 value로 쓴다(Go `Get`). 없거나 만료된
/// key는 캐시 미스로 오류가 아니며 아무것도 쓰지 않는다(빈 문자열 저장과 다르다). 입력이
/// 없거나 형이 틀리면, 저장된 값이 문자열이 아니면, 모델이 실패하면, `init` 전이면 오류다.
pub fn get(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let key: String = arg(ctx, specs, "key")?;
    let model = require_model()?;
    let Some(stored) = model.get(&key)? else {
        return Ok(());
    };
    let serde_json::Value::String(value) = stored else {
        return Err(format!("json: cannot unmarshal {stored} into Go value of type string").into());
    };
    specs_set(ctx, specs, "value", Rc::new(value))
}
