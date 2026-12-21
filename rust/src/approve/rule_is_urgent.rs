use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{arg, Context, Spec};

use super::num_arg::err_as_evidence;
use crate::internal::AnyMap;

/// request-metadata의 `"urgent"`가 `true`면 +1, 아니면 -1(Go `IsUrgent`; 키가 없거나 bool이
/// 아니면 긴급 아님). 입력이 없거나, nil이거나, map이 아니면 -1이고 그 오류가 증거다.
pub fn is_urgent(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let meta: AnyMap = arg(ctx, specs, "request-metadata")?;
        let urgent = meta
            .get("urgent")
            .and_then(|v| v.downcast_ref::<bool>())
            .copied()
            .unwrap_or(false);
        if !urgent {
            return Ok((-1.0, None));
        }
        Ok((1.0, None))
    })())
}
