use std::error::Error;
use std::rc::Rc;

use tangine::{arg, Context, Spec};

use super::new;

/// TANGDOWN 거절 do(Go `Response`): `{code: 403, message: "exam_close"}`로 `error`.`Response`
/// 한다. 늘 오류를 돌려줘 흐름을 멈춘다. 오류는 status = code, message = message인
/// `ServiceError`이다. 입력이 없거나 형이 틀리면 그냥 오류를 돌려준다.
pub fn response(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let code: i64 = arg(ctx, specs, "code")?;
    let message: String = arg(ctx, specs, "message")?;
    Err(Box::new(new(code, "", &message)))
}
