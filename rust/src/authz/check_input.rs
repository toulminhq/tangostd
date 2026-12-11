use std::any::Any;
use std::collections::HashMap;
use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, opt_arg, specs_get, Context, Spec};

use crate::internal::{is_nil, AnyMap};

/// `check`의 입력을 읽어 OPA `input` map과 `data.owners`를 만든다. 형이 틀리거나 필수
/// 입력이 없으면 오류.
pub(super) fn check_input(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(AnyMap, HashMap<String, AnyMap>), Box<dyn Error>> {
    let action = arg::<String>(ctx, specs, "action")?;
    let resource = arg::<String>(ctx, specs, "resource")?;
    let resource_id = opt_arg::<String>(ctx, specs, "resource-id")?;
    let owners = opt_arg::<HashMap<String, AnyMap>>(ctx, specs, "owners")?;
    let claim: Rc<dyn Any> = match specs_get(ctx, specs, "claim") {
        Some(c) if !is_nil(c.as_ref()) => c,
        _ => Rc::new(AnyMap::new()),
    };
    let input = AnyMap::from([
        ("claims".to_string(), claim),
        ("action".to_string(), Rc::new(action) as Rc<dyn Any>),
        ("resource".to_string(), Rc::new(resource)),
        ("resource_id".to_string(), Rc::new(resource_id)),
    ]);
    Ok((input, owners))
}
