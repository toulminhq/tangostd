use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, Context, Spec};

use super::num_arg::{err_as_evidence, num_arg};
use super::Budget;

/// amount가 budget의 `remaining` 이하면 +1, 아니면 -1(Go `IsUnderBudget`). amount는
/// `f64`·`i64`·`isize` 어느 것이든 된다. 입력이 없거나, 형이 틀리거나, nil이면 -1이고
/// 오류가 증거다.
pub fn is_under_budget(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let amount = num_arg(ctx, specs, "amount")?;
        let b: Budget = arg(ctx, specs, "budget")?;
        if amount > b.remaining {
            return Ok((-1.0, None));
        }
        Ok((1.0, None))
    })())
}
