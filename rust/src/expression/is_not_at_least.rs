use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{Context, Spec};

use super::judge::judge;

/// tangdown의 not "is at least"(이상이 아니면, Go `IsNotAtLeast`): `is_at_least`의 반대라 없거나
/// 수가 아닌 쪽이 있으면 +1.
pub fn is_not_at_least(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    Ok(judge(ctx, specs, "is at least", "target", true))
}
