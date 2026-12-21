use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{specs_get, Context, Spec};

use super::is_nil_value::is_nil_value;
use super::scalar_arg::{err_ev, scalar_arg};

/// rule: 입력 user가 있고 user-id가 resource-owner와 값으로 같으면 +1, 아니면 -1. ID는
/// 문자열이나 수이고 `5i64`, `"5"`, JSON 수 5가 같다. `"05"`나 `"5.0"`은 5가 아니다. user는
/// 선택(없거나 nil이면 -1, 근거 없음). user-id와 resource-owner는 필수다: 없거나 문자열·수가
/// 아니면 -1이고 근거는 입력 오류, nil이나 빈 ID는 -1, 근거 없음. [`OwnerSpec`](super::OwnerSpec)은
/// 기준이 없어 받기만 하고 읽지 않는다.
pub fn is_owner(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    if specs_get(ctx, specs, "user").is_none_or(|u| is_nil_value(u.as_ref())) {
        return Ok((-1.0, None));
    }
    let user_id = match scalar_arg(ctx, specs, "user-id") {
        Ok(s) => s,
        Err(e) => return Ok((-1.0, err_ev(e))),
    };
    let owner = match scalar_arg(ctx, specs, "resource-owner") {
        Ok(s) => s,
        Err(e) => return Ok((-1.0, err_ev(e))),
    };
    if user_id.is_empty() || user_id != owner {
        return Ok((-1.0, None));
    }
    Ok((1.0, None))
}
