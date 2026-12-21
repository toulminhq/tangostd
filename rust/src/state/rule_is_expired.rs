use std::any::Any;
use std::error::Error;
use std::rc::Rc;
use std::time::SystemTime;

use tangine::{arg, find_spec, Context, Spec};

use super::expiry_spec::ExpirySpec;
use super::scalar_arg::err_ev;

/// rule: 지금이 expires-at보다 뒤면 +1, 아니면 -1. expires-at은 형 있는 Spec
/// [`ExpirySpec`]으로도 받고(specs에서 이름으로 찾는다) 그쪽이 입력 expires-at보다 앞선다.
/// `ExpirySpec`이 없으면 expires-at(`SystemTime`)이 필수다: 없거나 형이 틀리면 -1이고
/// 근거는 입력 오류.
pub fn is_expired(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    let found = find_spec(specs, "ExpirySpec")
        .and_then(|s| (s.as_ref() as &dyn Any).downcast_ref::<ExpirySpec>())
        .map(|es| es.expires_at);
    let expires_at = match found {
        Some(t) => t,
        None => match arg::<SystemTime>(ctx, specs, "expires-at") {
            Ok(t) => t,
            Err(e) => return Ok((-1.0, err_ev(e))),
        },
    };
    if SystemTime::now() <= expires_at {
        return Ok((-1.0, None));
    }
    Ok((1.0, None))
}
