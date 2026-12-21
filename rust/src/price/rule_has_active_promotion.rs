use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{arg, Context, Spec};

use super::discount_arg::discount_arg;
use super::num_arg::err_as_evidence;
use super::Promotion;

/// promotions에 할인과 이름이 같은 활성 프로모션이 있으면 +1이고 할인(`DiscountSpec`)이 증거,
/// 아니면 -1(Go `HasActivePromotion`). 할인은 `DiscountSpec`이 붙었으면 그것, 아니면 discount
/// 입력이다. 입력이 없거나 형이 틀리면 -1이고 그 오류가 증거다.
pub fn has_active_promotion(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let db = discount_arg(ctx, specs)?;
        let promotions: Vec<Promotion> = arg(ctx, specs, "promotions")?;
        if promotions.iter().any(|p| p.name == db.name && p.active) {
            return Ok((1.0, Some(Rc::new(db) as Rc<dyn Any>)));
        }
        Ok((-1.0, None))
    })())
}
