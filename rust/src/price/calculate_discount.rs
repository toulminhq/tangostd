use std::error::Error;
use std::rc::Rc;
use tangine::{specs_set, Context, Spec};

pub fn calculate_discount(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    use super::{calc_discount::calc_discount, discount_arg::discount_arg, num_arg::num_arg};
    use crate::internal::{is_nil, nil, AnyMap};
    let base = num_arg(ctx, specs, "base-price")?;
    if base < 0. {
        return Err("price: negative base price".into());
    }
    if tangine::specs_get(ctx, specs, "discount").is_some_and(|v| is_nil(v.as_ref())) {
        return specs_set(ctx, specs, "item", nil());
    }
    let spec = discount_arg(ctx, specs)?;
    spec.validate()?;
    let amount = calc_discount(base, &spec);
    if !amount.is_finite() {
        return Err("price: non-finite discount".into());
    }
    let mut item = AnyMap::new();
    item.insert("amount".into(), Rc::new(amount));
    item.insert("discount".into(), Rc::new(spec));
    specs_set(ctx, specs, "item", Rc::new(item))
}
