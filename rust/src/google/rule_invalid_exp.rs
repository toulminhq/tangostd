use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{Context, Spec};

use super::claims_exp::claims_exp;
use super::first_rebuttal::rebuttal;

/// exp 클레임이 정수가 아니면 google_vouches를 반박한다(Go `invalidExp`).
pub(super) fn invalid_exp(
    ctx: &dyn Context,
    _specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    if claims_exp(ctx).is_some() {
        return Ok((-1.0, None));
    }
    Ok(rebuttal("google: invalid exp"))
}
