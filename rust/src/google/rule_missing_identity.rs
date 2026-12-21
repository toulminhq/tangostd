use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{Context, Spec};

use super::claims_fact::claims_fact;
use super::first_rebuttal::rebuttal;
use super::identity_parts::identity_parts;

/// sub와 email이 신원을 이루지 못하면(identity_parts) google_vouches를 반박한다(Go
/// `missingIdentity`).
pub(super) fn missing_identity(
    ctx: &dyn Context,
    _specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    if identity_parts(&claims_fact(ctx, "sub"), &claims_fact(ctx, "email")).3 {
        return Ok((-1.0, None));
    }
    Ok(rebuttal("google: missing subject or email"))
}
