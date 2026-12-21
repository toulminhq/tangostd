use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{Context, Spec};

use super::judge::judge;

/// tangdown의 "is greater than"(Go `IsGreaterThan`): 두 `%v` 꼴을 f64로 읽어 value > target이면
/// +1. value가 없거나 한쪽이 수로 읽히지 않으면 -1.
pub fn is_greater_than(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    Ok(judge(ctx, specs, "is greater than", "target", false))
}
