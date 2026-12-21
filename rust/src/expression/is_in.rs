use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{Context, Spec};

use super::judge::judge;

/// tangdown의 "is in"(Go `IsIn`): value가 있고 list의 항목이면 +1. list는 `Vec<Rc<dyn Any>>`(TANGDOWN
/// 배열 리터럴; 원소를 `equals` 규칙으로 비교), `Vec<String>`, `tangine::StringListSpec`(문자열
/// 항목을 value의 `%v` 꼴과 정확히 비교)이거나, 그 밖의 값은 `%v` 꼴을 쉼표로 나누고 공백을
/// 다듬은 목록이다. value가 없으면 -1.
pub fn is_in(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    Ok(judge(ctx, specs, "is in", "list", false))
}
