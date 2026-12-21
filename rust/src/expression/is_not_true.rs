use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{specs_get, Context, Spec};

use super::decide::decide;

/// tangdown의 부정 bool 조건(`x` 이 아니고, Go `IsNotTrue`): not (`x` equals "true"). value의 `%v`
/// 꼴이 정확히 "true"가 아니면 +1이라 value가 없으면 +1.
pub fn is_not_true(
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
        true,
    ))
}
