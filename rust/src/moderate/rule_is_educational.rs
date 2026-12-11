use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, Context, Spec};

use super::arg_num::err_as_evidence;

/// 입력 channel-type이 `"education"`면 +1, 아니면 -1(Go `IsEducational`). channel-type이 없거나
/// 문자열이 아니면 -1이고 그 오류가 증거다. Moderator에서는 채널에 묶는다:
/// `InSpec{name: "channel-type", path: ["channel", "Type"]}`.
pub fn is_educational(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let channel_type: String = arg(ctx, specs, "channel-type")?;
        if channel_type != "education" {
            return Ok((-1.0, None));
        }
        Ok((1.0, None))
    })())
}
