use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{Context, Spec};

use super::judge::judge;

/// tangdown의 not "equals"(같지 않으면, Go `NotEquals`): `equals`의 반대라 value가 없으면 +1.
pub fn not_equals(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    Ok(judge(ctx, specs, "equals", "target", true))
}
