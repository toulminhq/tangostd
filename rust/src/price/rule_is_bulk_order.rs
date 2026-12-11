use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{find_spec, Context, Spec};

use super::num_arg::{err_as_evidence, num_arg};
use super::BulkOrderSpec;

/// quantity가 최소 수량 이상이면 +1, 아니면 -1(Go `IsBulkOrder`). 최소 수량은 `BulkOrderSpec`이
/// 붙었으면 그 `min_quantity`, 아니면 min-quantity 입력이다. 두 수는 `i64`·`isize`·`f64` 어느
/// 것이든 된다. 입력이 없거나 형이 틀리면 -1이고 그 오류가 증거다.
pub fn is_bulk_order(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let q = num_arg(ctx, specs, "quantity")?;
        let min_qty = match find_spec(specs, "BulkOrderSpec")
            .and_then(|s| (s.as_ref() as &dyn Any).downcast_ref::<BulkOrderSpec>())
        {
            Some(b) => b.min_quantity as f64,
            None => num_arg(ctx, specs, "min-quantity")?,
        };
        if q < min_qty {
            return Ok((-1.0, None));
        }
        Ok((1.0, None))
    })())
}
