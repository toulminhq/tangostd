use std::any::Any;
use std::collections::HashMap;
use std::error::Error;
use std::rc::Rc;

use tangine::{specs_get, Context, InSpec, Spec};

use super::set_kind::set_kind;
use super::{Kind, Value};
use crate::internal::nil;

/// TANGDOWN 성공 응답 do(Go `JSON`):
///
/// ```text
/// {user: 맥락["user"]} 로 `response`.`JSON` 한다
/// ```
///
/// 인자 객체 전체가 응답 본문이다: 입력 이름마다 본문 필드이고 그 값(지금 푼 ctx 참조나
/// 리터럴)이 필드 값이다. 없는 ctx 참조는 nil(JSON null)이 된다. 응답을 `Kind::Json`, status
/// 0(호스트가 연산의 OpenAPI 성공 상태로 답한다)과 그 body로 두고, 더한 헤더와 쿠키는 남기며,
/// 워크플로를 멈추지 않는다. 출력은 무시한다.
pub fn json(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let mut body: HashMap<String, Rc<dyn Any>> = HashMap::new();
    for sp in specs {
        let Some(input) = (sp.as_ref() as &dyn Any).downcast_ref::<InSpec>() else {
            continue;
        };
        let v = specs_get(ctx, specs, &input.name).unwrap_or_else(nil);
        body.insert(input.name.clone(), v);
    }
    set_kind(
        ctx,
        Value {
            kind: Kind::Json,
            body: Some(body),
            ..Default::default()
        },
    );
    Ok(())
}
