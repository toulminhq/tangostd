use std::rc::Rc;

use tangine::Context;

use super::{from, Value, CTX_KEY};

/// `next`를 응답으로 두되 이미 더한 headers와 cookies는 넘겨받는다(Header/Cookie do는 종류 do
/// 앞뒤 어디서나 돌 수 있다).
pub(super) fn set_kind(ctx: &dyn Context, mut next: Value) {
    let cur = from(ctx).unwrap_or_default();
    next.headers = cur.headers;
    next.cookies = cur.cookies;
    ctx.set(CTX_KEY, Rc::new(next));
}
