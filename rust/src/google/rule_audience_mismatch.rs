use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{Context, Spec};

use super::claims_fact::claims_fact;
use super::first_rebuttal::rebuttal;

/// aud 클레임이 문맥의 client-id와 다르면 google_vouches를 반박한다(Go
/// `audienceMismatch`): 다른 앱에 발급된 토큰.
pub(super) fn audience_mismatch(
    ctx: &dyn Context,
    _specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    let id = ctx.get("client-id");
    let id = id.as_ref().and_then(|v| v.downcast_ref::<String>());
    if id == Some(&claims_fact(ctx, "aud")) {
        return Ok((-1.0, None));
    }
    Ok(rebuttal("google: audience mismatch"))
}
