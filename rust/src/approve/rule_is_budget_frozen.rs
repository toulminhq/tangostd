use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{arg, Context, Spec};

use super::num_arg::err_as_evidence;
use super::Budget;

/// budget이 동결이면 +1, 아니면 -1(Go `IsBudgetFrozen`). budget이 없거나, `Budget`이 아니거나,
/// nil이면 -1이고 오류가 증거다(nil은 tangine의 "nil value" 오류).
pub fn is_budget_frozen(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let b: Budget = arg(ctx, specs, "budget")?;
        if !b.frozen {
            return Ok((-1.0, None));
        }
        Ok((1.0, None))
    })())
}
