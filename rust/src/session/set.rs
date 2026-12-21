use std::error::Error;
use std::rc::Rc;
use std::time::Duration;

use tangine::{arg, Context, Spec};

use super::require_model::require_model;

/// do: value를 key로 ttl초 동안 패키지 모델에 저장한다(Go `Set`). 입력: key, value(string),
/// ttl(int64 초). 0 이하 ttl은 곧바로 만료된다. 입력이 없거나 형이 틀리면, 모델이
/// 실패하면, `init` 전이면 오류다.
pub fn set(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let key: String = arg(ctx, specs, "key")?;
    let value: String = arg(ctx, specs, "value")?;
    let ttl: i64 = arg(ctx, specs, "ttl")?;
    let model = require_model()?;
    model.set(
        &key,
        &serde_json::Value::String(value),
        Duration::from_secs(ttl.max(0) as u64),
    )
}
