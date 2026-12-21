use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{Context, Spec};

use super::judge::judge;

/// tangdown의 not "is in"(중 하나가 아니면, Go `IsNotIn`): `is_in`의 반대라 value가 없으면 +1.
pub fn is_not_in(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    Ok(judge(ctx, specs, "is in", "list", true))
}
