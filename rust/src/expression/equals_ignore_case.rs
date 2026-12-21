use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{Context, Spec};

use super::judge::judge;

/// 대소문자를 접어 비교하는 `equals`(Go `EqualsIgnoreCase`, `strings.EqualFold`): value가 있고
/// 그 `%v` 꼴이 target의 것과 대소문자를 빼고 같으면 +1, 아니면 -1. 공백은 다듬지 않는다.
/// value가 없으면 -1, target이 없으면 nil이다.
pub fn equals_ignore_case(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    Ok(judge(ctx, specs, "equals ignoring case", "target", false))
}
