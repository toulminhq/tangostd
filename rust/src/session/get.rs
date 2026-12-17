use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, specs_set, Context, Spec};

use super::require_model::require_model;

/// do: 패키지 모델에서 key를 읽어 저장된 문자열을 value로 쓴다(Go `Get`). 없거나 만료된
/// key는 found=false와 빈 문자열을 쓴다. 저장된 빈 문자열은 found=true다. 입력이 없거나 형이
/// 틀리면, 저장된 값이 문자열이 아니면, 모델이 실패하면, `init` 전이면 오류다.
pub fn get(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let key: String = arg(ctx, specs, "key")?;
    let model = require_model()?;
    let (found, value) = match model.get(&key)? {
        Some(serde_json::Value::String(value)) => (true, value),
        None => (false, String::new()),
        Some(stored) => {
            return Err(
                format!("json: cannot unmarshal {stored} into Go value of type string").into(),
            )
        }
    };
    specs_set(ctx, specs, "found", Rc::new(found))?;
    specs_set(ctx, specs, "value", Rc::new(value))
}
