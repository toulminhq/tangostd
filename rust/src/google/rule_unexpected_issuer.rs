use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{Context, Spec};

use super::claims_fact::claims_fact;
use super::first_rebuttal::rebuttal;

/// iss가 "accounts.google.com"도 "https://accounts.google.com"도 아니면 google_vouches를
/// 반박한다(Go `unexpectedIssuer`).
pub(super) fn unexpected_issuer(
    ctx: &dyn Context,
    _specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    let iss = claims_fact(ctx, "iss");
    if iss == "accounts.google.com" || iss == "https://accounts.google.com" {
        return Ok((-1.0, None));
    }
    Ok(rebuttal("google: unexpected issuer"))
}
