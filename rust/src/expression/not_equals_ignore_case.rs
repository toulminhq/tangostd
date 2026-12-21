use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{Context, Spec};

use super::judge::judge;

/// `equals_ignore_case`의 반대(Go `NotEqualsIgnoreCase`): value가 없으면 +1.
pub fn not_equals_ignore_case(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    Ok(judge(ctx, specs, "equals ignoring case", "target", true))
}
