use std::rc::Rc;

use toulmin::Context;

use super::{from, Cookie, CTX_KEY};

/// 현재 Value의 cookies에 `c`를 더해 둔다(복사본에 더하므로 앞서 `from`으로 읽은 Value는 그대로다).
pub(super) fn add_cookie(ctx: &dyn Context, c: Cookie) {
    let mut cur = from(ctx).unwrap_or_default();
    cur.cookies.push(c);
    ctx.set(CTX_KEY, Rc::new(cur));
}
