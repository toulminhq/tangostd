use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{arg, specs_get, Context, Spec};

use super::rate_limiter::RateLimiter;
use super::scalar_arg::err_ev;
use crate::internal::{is_nil, type_name};

/// rule: rate-limiter가 client-ip를 제한했다고 하면 +1, 아니면 -1. rate-limiter
/// (`Rc<dyn RateLimiter>`)는 선택(없거나 nil이면 -1, 근거 없음), client-ip는 필수다. 없거나
/// 형이 틀리면 -1이고 근거는 입력 오류.
pub fn is_rate_limited(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    // Go `OptArg[RateLimiter]`: 트레이트 객체는 `Default`가 없어 opt_arg 대신 직접 읽는다.
    let limiter = match specs_get(ctx, specs, "rate-limiter") {
        None => return Ok((-1.0, None)),
        Some(v) if is_nil(v.as_ref()) => return Ok((-1.0, None)),
        Some(v) => match v.downcast_ref::<Rc<dyn RateLimiter>>() {
            Some(l) => l.clone(),
            None => {
                let e = format!(
                    "tangine: input \"rate-limiter\": want RateLimiter, got {}",
                    type_name(v.as_ref())
                );
                return Ok((-1.0, err_ev(e.into())));
            }
        },
    };
    let client_ip = match arg::<String>(ctx, specs, "client-ip") {
        Ok(s) => s,
        Err(e) => return Ok((-1.0, err_ev(e))),
    };
    if !limiter.is_limited(&client_ip) {
        return Ok((-1.0, None));
    }
    Ok((1.0, None))
}
