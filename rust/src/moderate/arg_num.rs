use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{specs_get, Context, Spec};

use crate::internal::{fmt_float, type_name};

/// 필수 입력 `name`을 수로 읽는다(Go `argNum`). `f64`·`i64`(TANGDOWN 리터럴)·`isize`(Go `int`)만
/// 받고, 없음·nil·다른 형·NaN·±Inf는 오류다.
pub(super) fn arg_num(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
    name: &str,
) -> Result<f64, Box<dyn Error>> {
    let Some(v) = specs_get(ctx, specs, name) else {
        return Err(format!("moderate: missing input {name:?}").into());
    };
    let n = if let Some(x) = v.downcast_ref::<f64>() {
        *x
    } else if let Some(x) = v.downcast_ref::<i64>() {
        *x as f64
    } else if let Some(x) = v.downcast_ref::<isize>() {
        *x as f64
    } else {
        return Err(format!(
            "moderate: input {name:?}: want a number, got {}",
            type_name(v.as_ref())
        )
        .into());
    };
    if !n.is_finite() {
        return Err(format!(
            "moderate: input {name:?}: {} is not a finite number",
            fmt_float(n, false)
        )
        .into());
    }
    Ok(n)
}

/// 규칙 본문의 오류를 Go처럼 verdict -1과 증거(`Box<dyn Error>`)로 바꾼다. 규칙은 늘 `Ok`다.
pub(super) fn err_as_evidence(
    r: Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>,
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    Ok(r.unwrap_or_else(|e| (-1.0, Some(Rc::new(e) as Rc<dyn Any>))))
}
