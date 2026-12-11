use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{find_spec, specs_get, Context, Spec};

use super::is_nil_value::is_nil_value;
use super::role_spec::RoleSpec;
use super::scalar_arg::{err_ev, scalar_arg};

/// rule: 입력 user가 있고 user-role이 요구 역할과 값으로 같으면 +1, 아니면 -1. 요구 역할은
/// 입력 role이고 형 있는 Spec [`RoleSpec`]으로도 받는다(specs에서 이름으로 찾고 입력보다
/// 앞선다). 역할은 문자열이나 수이고 [`is_owner`](super::is_owner)의 ID처럼 견준다.
/// user는 선택(없거나 nil이면 -1, 근거 없음). user-role과, `RoleSpec`이 없으면 role은
/// 필수다: 없거나 문자열·수가 아니면 -1이고 근거는 입력 오류, nil이나 빈 역할은 -1, 근거 없음.
pub fn is_in_role(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    if specs_get(ctx, specs, "user").is_none_or(|u| is_nil_value(u.as_ref())) {
        return Ok((-1.0, None));
    }
    let user_role = match scalar_arg(ctx, specs, "user-role") {
        Ok(s) => s,
        Err(e) => return Ok((-1.0, err_ev(e))),
    };
    let found = find_spec(specs, "RoleSpec")
        .and_then(|s| (s.as_ref() as &dyn Any).downcast_ref::<RoleSpec>())
        .map(|rs| rs.role.clone());
    let want = match found {
        Some(r) => r,
        None => match scalar_arg(ctx, specs, "role") {
            Ok(s) => s,
            Err(e) => return Ok((-1.0, err_ev(e))),
        },
    };
    if user_role.is_empty() || user_role != want {
        return Ok((-1.0, None));
    }
    Ok((1.0, None))
}
