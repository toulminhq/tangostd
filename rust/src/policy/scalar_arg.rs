use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{specs_get, Context, Spec};

use super::scalar_form::scalar_form;
use crate::internal::{is_nil, type_name};

/// 오류를 근거 값으로 싼다(`Rc<dyn Any>` 안의 `Box<dyn Error>`).
pub(super) fn err_ev(e: Box<dyn Error>) -> Option<Rc<dyn Any>> {
    Some(Rc::new(e))
}

/// 필수 입력 `name`의 [`scalar_form`]. nil은 `""`(호출 측이 언제나 다르다고 본다). 입력이
/// 없거나 문자열·수가 아니면 오류.
pub(super) fn scalar_arg(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
    name: &str,
) -> Result<String, Box<dyn Error>> {
    let Some(v) = specs_get(ctx, specs, name) else {
        return Err(format!("policy: missing input {name:?}").into());
    };
    if is_nil(v.as_ref()) {
        return Ok(String::new());
    }
    scalar_form(v.as_ref()).ok_or_else(|| {
        format!(
            "policy: input {name:?}: want string or number, got {}",
            type_name(v.as_ref())
        )
        .into()
    })
}
