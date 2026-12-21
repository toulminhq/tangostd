use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{Context, Spec};

use super::judge::judge;

/// tangdown의 "is empty"(Go `IsEmpty`): value가 없거나 nil이거나 `%v` 꼴이 ""이면(빈 목록·맵도) +1,
/// 아니면 -1.
pub fn is_empty(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    Ok(judge(ctx, specs, "is empty", "", false))
}
