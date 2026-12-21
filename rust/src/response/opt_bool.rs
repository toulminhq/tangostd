use std::error::Error;
use std::rc::Rc;

use tangine::{opt_arg, specs_get, Context, Spec};

/// 선택 bool 입력 `name`을 읽는다. 입력이 없거나 ctx 경로가 없으면 `def`, nil이면 false,
/// 다른 형이면 오류다.
pub(super) fn opt_bool(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
    name: &str,
    def: bool,
) -> Result<bool, Box<dyn Error>> {
    if specs_get(ctx, specs, name).is_none() {
        return Ok(def);
    }
    opt_arg::<bool>(ctx, specs, name)
}
