use std::any::Any;
use std::collections::HashMap;
use std::error::Error;
use std::rc::Rc;

use tangine::{arg, opt_arg, Context, Spec};

use super::set_kind::set_kind;
use super::{Kind, Value};

/// 상태를 정한 JSON 응답 do(Go `JSONStatus`), 성공 응답이 둘 이상인 연산용:
///
/// ```text
/// {status: 202, body: {job: 맥락["job"]}} 로 `response`.`JSONStatus` 한다
/// ```
///
/// 입력: status(int64, 100–599, 필수)와 body(map[string]any, 선택 — 없거나 nil이면 빈 객체).
/// 상태가 본문 밖에 있으므로 본문 필드 이름을 예약하지 않는다.
pub fn json_status(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let status: i64 = arg(ctx, specs, "status")?;
    if !(100..=599).contains(&status) {
        return Err(format!("response: JSONStatus: status {status} is not an HTTP status").into());
    }
    let body: HashMap<String, Rc<dyn Any>> = opt_arg(ctx, specs, "body")?;
    set_kind(
        ctx,
        Value {
            kind: Kind::Json,
            status,
            body: Some(body),
            ..Default::default()
        },
    );
    Ok(())
}
