use std::error::Error;
use std::rc::Rc;
use toulmin::{specs_set, Context, Spec};

pub fn cap_discount(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    use super::num_arg::num_arg;
    let base = num_arg(ctx, specs, "base-price")?;
    let total = num_arg(ctx, specs, "total")?;
    let cap = num_arg(ctx, specs, "cap")?;
    if total < 0. || base < 0. {
        return Err("price: negative price or total".into());
    }
    let discount = base.min(if cap > 0. { total.min(cap) } else { total });
    specs_set(ctx, specs, "discount", Rc::new(discount))?;
    specs_set(ctx, specs, "final", Rc::new(base - discount))
}
