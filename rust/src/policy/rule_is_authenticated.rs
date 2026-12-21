use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{specs_get, Context, Spec};

use super::is_nil_value::is_nil_value;

/// rule: 입력 user가 있고 nil이 아니면 +1, 아니면 -1(근거 없음). user는 선택이고 형은 무엇이든.
pub fn is_authenticated(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    match specs_get(ctx, specs, "user") {
        Some(u) if !is_nil_value(u.as_ref()) => Ok((1.0, None)),
        _ => Ok((-1.0, None)),
    }
}
