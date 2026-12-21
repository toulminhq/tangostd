use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{Context, Spec};

use super::claims_fact::claims_fact;
use super::first_rebuttal::rebuttal;

/// email-verified가 정확히 "true"가 아니면 google_vouches를 반박한다(Go `emailNotVerified`).
pub(super) fn email_not_verified(
    ctx: &dyn Context,
    _specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    if claims_fact(ctx, "email-verified") == "true" {
        return Ok((-1.0, None));
    }
    Ok(rebuttal("google: email not verified"))
}
