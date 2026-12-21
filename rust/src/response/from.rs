use tangine::Context;

use super::{Value, CTX_KEY};

/// ctx["response"]에 둔 [`Value`]를 읽는다(Go `From`). 응답 do가 돌지 않았거나 그 키에 다른
/// 값이 있으면 `None`이다.
pub fn from(ctx: &dyn Context) -> Option<Value> {
    ctx.get(CTX_KEY)?.downcast_ref::<Value>().cloned()
}
