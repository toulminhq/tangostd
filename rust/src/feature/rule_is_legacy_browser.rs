use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{opt_arg, Context, Spec};

use super::arg_num::err_as_evidence;

/// 입력 legacy-browser이 `true`면 +1, 아니면 -1(Go `IsLegacyBrowser`). legacy-browser은 선택이라 없으면 거짓(증거
/// 없음)이고, bool이 아니면 -1이고 그 오류가 증거다. TANGDOWN에서는 사용자 속성에 묶는다:
/// `InSpec{name: "legacy-browser", path: ["attributes", "legacy_browser"]}`.
pub fn is_legacy_browser(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let v: bool = opt_arg(ctx, specs, "legacy-browser")?;
        if !v {
            return Ok((-1.0, None));
        }
        Ok((1.0, None))
    })())
}
