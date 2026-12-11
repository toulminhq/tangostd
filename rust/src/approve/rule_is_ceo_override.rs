use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, Context, Spec};

use super::num_arg::err_as_evidence;

/// approver-role이 `"ceo"`면 +1, 아니면 -1(Go `IsCEOOverride`). 입력이 없거나 형이 틀리면
/// -1이고 그 오류가 증거다.
pub fn is_ceo_override(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let role: String = arg(ctx, specs, "approver-role")?;
        if role != "ceo" {
            return Ok((-1.0, None));
        }
        Ok((1.0, None))
    })())
}
