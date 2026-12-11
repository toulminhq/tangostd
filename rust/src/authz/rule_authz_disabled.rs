use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, Spec};

/// 예외: 사실 `disabled`가 참이면(DISABLE_AUTHZ=1) 기본 거부를 막는다.
pub(super) fn authz_disabled(
    ctx: &dyn Context,
    _specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    let on = ctx
        .get("disabled")
        .is_some_and(|v| v.downcast_ref::<bool>() == Some(&true));
    Ok((if on { 1.0 } else { -1.0 }, None))
}
