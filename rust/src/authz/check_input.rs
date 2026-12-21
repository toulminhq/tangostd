use std::collections::HashMap;
use std::error::Error;
use std::rc::Rc;

use crate::internal::AnyMap;
use tangine::{arg, opt_arg, specs_get, Context, Spec};

/// 필수 인자와 선택 인자의 타입만 검사한다. claim은 임의 타입이다.
pub(super) fn check_input(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    arg::<String>(ctx, specs, "action")?;
    arg::<String>(ctx, specs, "resource")?;
    opt_arg::<String>(ctx, specs, "resource-id")?;
    if let Some(owners) = specs_get(ctx, specs, "owners") {
        if !owners.is::<()>() && !owners.is::<HashMap<String, AnyMap>>() {
            return Err("authz: owners must be a nested ownership map".into());
        }
    }
    Ok(())
}
