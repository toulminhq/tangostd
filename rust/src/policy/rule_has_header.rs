use std::any::Any;
use std::collections::HashMap;
use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, find_spec, opt_arg, Context, Spec};

use super::header_spec::HeaderSpec;
use super::scalar_arg::err_ev;

/// rule: headers에 헤더 이름의 값이 비지 않게 있으면 +1, 아니면 -1. 헤더 이름은 입력
/// header이고 형 있는 Spec [`HeaderSpec`]으로도 받는다(specs에서 이름으로 찾고 입력보다
/// 앞선다). headers는 선택(없으면 빈 것). 헤더 이름이 없거나 입력 형이 틀리면 -1이고 근거는
/// 입력 오류.
pub fn has_header(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    let found = find_spec(specs, "HeaderSpec")
        .and_then(|s| (s.as_ref() as &dyn Any).downcast_ref::<HeaderSpec>())
        .map(|hs| hs.header.clone());
    let name = match found {
        Some(n) => n,
        None => match arg::<String>(ctx, specs, "header") {
            Ok(n) => n,
            Err(e) => return Ok((-1.0, err_ev(e))),
        },
    };
    let headers = match opt_arg::<HashMap<String, String>>(ctx, specs, "headers") {
        Ok(h) => h,
        Err(e) => return Ok((-1.0, err_ev(e))),
    };
    if headers.get(&name).is_none_or(|v| v.is_empty()) {
        return Ok((-1.0, None));
    }
    Ok((1.0, None))
}
