use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{arg, Context, Spec};

use super::discount_arg::discount_arg;
use super::num_arg::{err_as_evidence, num_arg};
use super::Coupon;

/// 어떤 쿠폰의 `min_price`가 base-price 이하면 +1이고 할인(`DiscountSpec`)이 증거, 아니면 -1
/// (Go `HasCoupon`). 할인은 `DiscountSpec`이 붙었으면 그것, 아니면 discount 입력이다. base-price는
/// `f64`·`i64`·`isize` 어느 것이든 된다. 입력이 없거나 형이 틀리면 -1이고 그 오류가 증거다.
pub fn has_coupon(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let db = discount_arg(ctx, specs)?;
        let bp = num_arg(ctx, specs, "base-price")?;
        let coupons: Vec<Coupon> = arg(ctx, specs, "coupons")?;
        if coupons.iter().any(|c| bp >= c.min_price) {
            return Ok((1.0, Some(Rc::new(db) as Rc<dyn Any>)));
        }
        Ok((-1.0, None))
    })())
}
