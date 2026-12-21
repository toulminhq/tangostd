use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{Context, Spec};

use super::judge::judge;

/// tangdown의 "is not empty"(Go `IsNotEmpty`): value가 있고 nil이 아니며 `%v` 꼴이 ""이 아니면 +1,
/// 아니면 -1.
pub fn is_not_empty(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    Ok(judge(ctx, specs, "is not empty", "", false))
}
