use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, Spec};

/// 클레임 그래프의 일반 규칙(Go `googleVouches`): fetch_tokeninfo가 Google의 답을 받았으므로
/// 반박 규칙(audience, issuer, exp, email_verified, 신원 꼴)이 반박하지 않으면 신원을 받는다.
pub(super) fn google_vouches(
    _ctx: &dyn Context,
    _specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    Ok((1.0, None))
}
