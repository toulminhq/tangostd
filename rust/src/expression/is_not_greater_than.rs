use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{Context, Spec};

use super::judge::judge;

/// tangdown의 not "is greater than"(보다 크지 않으면, Go `IsNotGreaterThan`): `is_greater_than`의
/// 반대라 없거나 수가 아닌 쪽이 있으면 +1.
pub fn is_not_greater_than(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    Ok(judge(ctx, specs, "is greater than", "target", true))
}
