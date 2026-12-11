use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{find_spec, Context, Spec};

use super::num_arg::{err_as_evidence, num_arg};
use super::ThresholdSpec;

/// amount가 기준 이하면 +1, 아니면 -1(Go `IsSmallAmount`). 기준은 `ThresholdSpec`이 붙었으면
/// 그 `max`, 아니면 max 입력이다. 두 수는 `f64`·`i64`·`isize` 어느 것이든 된다. 입력이 없거나
/// 형이 틀리면 -1이고 그 오류가 증거다.
pub fn is_small_amount(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let amount = num_arg(ctx, specs, "amount")?;
        let limit = match find_spec(specs, "ThresholdSpec")
            .and_then(|s| (s.as_ref() as &dyn Any).downcast_ref::<ThresholdSpec>())
        {
            Some(t) => t.max,
            None => num_arg(ctx, specs, "max")?,
        };
        if amount > limit {
            return Ok((-1.0, None));
        }
        Ok((1.0, None))
    })())
}
