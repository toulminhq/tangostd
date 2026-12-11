use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, find_spec, Context, Spec};

use super::DiscountSpec;

/// 붙은 `DiscountSpec`을, 없으면 discount 입력(`DiscountSpec` 값)을 돌려준다(Go `discountArg`).
/// discount 입력이 없거나, 형이 틀리거나, nil이면 오류다(nil은 toulmin의 "nil value" 오류).
pub(super) fn discount_arg(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<DiscountSpec, Box<dyn Error>> {
    if let Some(db) = find_spec(specs, "DiscountSpec")
        .and_then(|s| (s.as_ref() as &dyn Any).downcast_ref::<DiscountSpec>())
    {
        return Ok(db.clone());
    }
    arg(ctx, specs, "discount")
}
