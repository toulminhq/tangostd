use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, Spec};

use super::scalar_arg::{err_ev, scalar_arg};

/// rule: current-state가 from(전이 요청의 출발 상태)과 값으로 같으면 +1, 아니면 -1.
/// 상태는 문자열이나 수이고 [`is_owner`](super::is_owner)의 ID처럼 견준다(`2i64` = `"2"`).
/// 두 입력 모두 필수다: 없거나 문자열·수가 아니면 -1이고 근거는 입력 오류, nil이나 빈
/// 상태는 -1, 근거 없음.
pub fn is_current_state(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    let from = match scalar_arg(ctx, specs, "from") {
        Ok(s) => s,
        Err(e) => return Ok((-1.0, err_ev(e))),
    };
    let current = match scalar_arg(ctx, specs, "current-state") {
        Ok(s) => s,
        Err(e) => return Ok((-1.0, err_ev(e))),
    };
    if current.is_empty() || current != from {
        return Ok((-1.0, None));
    }
    Ok((1.0, None))
}
