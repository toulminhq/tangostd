use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{Context, Spec};

use super::judge::judge;

/// tangdown의 "equals"(Go `Equals`): value가 있고 그 `%v` 꼴이 target의 것과 같으면 +1(그래서
/// `5i64`는 `"5"`와 같다), 아니면 -1. value가 없으면 -1, target이 없으면 nil이다.
pub fn equals(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    Ok(judge(ctx, specs, "equals", "target", false))
}
