use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, Spec};

use super::set_kind::set_kind;
use super::{Kind, Value};

/// 204 No Content로 답하는 do(Go `NoContent`, `Kind::NoContent`). 더한 헤더와 쿠키는 남긴다.
/// 입력을 받지 않는다.
pub fn no_content(ctx: &dyn Context, _specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    set_kind(
        ctx,
        Value {
            kind: Kind::NoContent,
            status: 204,
            ..Default::default()
        },
    );
    Ok(())
}
