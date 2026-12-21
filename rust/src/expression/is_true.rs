use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{specs_get, Context, Spec};

use super::decide::decide;

/// tangdown의 맨 bool 조건(`x` 이면, Go `IsTrue`): tangdown는 이를 `x` equals "true"로 읽는다. value의
/// `%v` 꼴이 정확히 "true"(bool true 또는 문자열 "true")면 +1, 아니면 -1. value가 없으면 -1.
pub fn is_true(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    let lhs = specs_get(ctx, specs, "value");
    let ok = lhs.is_some();
    let lhs: Rc<dyn Any> = lhs.unwrap_or_else(|| Rc::new(()));
    Ok(decide(
        "equals",
        &lhs,
        ok,
        &(Rc::new("true".to_string()) as Rc<dyn Any>),
        true,
        false,
    ))
}
