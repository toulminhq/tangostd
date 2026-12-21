use std::error::Error;
use std::rc::Rc;
use tangine::{specs_set, Context, Spec};

pub fn sum_discounts(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    use super::DiscountSpec;
    use crate::internal::{is_nil, AnyList, AnyMap};
    let items: AnyList = tangine::arg(ctx, specs, "items")?;
    let mut applied = Vec::new();
    let mut total = 0.;
    for (i, item) in items.iter().enumerate() {
        if is_nil(item.as_ref()) {
            continue;
        }
        let invalid = || format!("price: invalid discount item {i}");
        let line = item.downcast_ref::<AnyMap>().ok_or_else(invalid)?;
        let discount = line
            .get("discount")
            .and_then(|v| v.downcast_ref::<DiscountSpec>())
            .ok_or_else(invalid)?;
        let amount = *line
            .get("amount")
            .and_then(|v| v.downcast_ref::<f64>())
            .ok_or_else(invalid)?;
        total += amount;
        if amount < 0. || !total.is_finite() {
            return Err(invalid().into());
        }
        applied.push(discount.clone());
    }
    specs_set(ctx, specs, "applied", Rc::new(applied))?;
    specs_set(ctx, specs, "total", Rc::new(total))
}
