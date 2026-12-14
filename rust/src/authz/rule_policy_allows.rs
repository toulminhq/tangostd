use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use super::denial_reason::err_ev;
use toulmin::{Context, Spec};

/// 오류 없이 정확히 +1을 반환한 호스트 판정만 기본 거부를 반박한다.
pub(super) fn policy_allows(
    ctx: &dyn Context,
    _specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    if let Some(error) = ctx.get("policy-error") {
        return Ok((-1.0, Some(error)));
    }
    if ctx
        .get("policy-verdict")
        .is_some_and(|v| v.downcast_ref::<f64>() == Some(&1.0))
    {
        return Ok((1.0, None));
    }
    Ok((-1.0, err_ev("forbidden".into())))
}
