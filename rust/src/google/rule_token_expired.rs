use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, Spec};

use super::claims_exp::claims_exp;
use super::first_rebuttal::rebuttal;

/// exp가 now(문맥의 Unix 초) 이하면 google_vouches를 반박한다(Go `tokenExpired`). 읽히지
/// 않는 exp는 invalid_exp가 보고한다. 문맥에 now가 없으면 오류다(Go는 panic).
pub(super) fn token_expired(
    ctx: &dyn Context,
    _specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    let Some(exp) = claims_exp(ctx) else {
        return Ok((-1.0, None));
    };
    let now = ctx.get("now");
    let Some(&now) = now.as_ref().and_then(|v| v.downcast_ref::<i64>()) else {
        return Err("google: now missing from the claims context".into());
    };
    if now < exp {
        return Ok((-1.0, None));
    }
    Ok(rebuttal("google: token expired"))
}
