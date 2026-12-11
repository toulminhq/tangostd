use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, find_spec, Context, Spec};

use super::ip_list_spec::IPListSpec;
use super::same_ip::same_ip;
use super::scalar_arg::err_ev;

/// rule: client-ip가 IP 목록에 있으면 +1, 아니면 -1. 목록은 입력 list이고 형 있는 Spec
/// [`IPListSpec`]으로도 받는다(specs에서 이름으로 찾고 입력보다 앞선다). client-ip와,
/// `IPListSpec`이 없으면 list는 필수다: 없거나 형이 틀리면 -1이고 근거는 입력 오류.
/// 주소는 IP로 견준다(`"::ffff:10.0.0.1"`은 `"10.0.0.1"`). 빈 client-ip는 어디에도 없다.
pub fn is_ip_in_list(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    let found = find_spec(specs, "IPListSpec")
        .and_then(|s| (s.as_ref() as &dyn Any).downcast_ref::<IPListSpec>())
        .map(|ls| ls.list.clone());
    let list = match found {
        Some(l) => l,
        None => match arg::<Vec<String>>(ctx, specs, "list") {
            Ok(l) => l,
            Err(e) => return Ok((-1.0, err_ev(e))),
        },
    };
    let client_ip = match arg::<String>(ctx, specs, "client-ip") {
        Ok(s) => s,
        Err(e) => return Ok((-1.0, err_ev(e))),
    };
    if list.iter().any(|ip| same_ip(ip, &client_ip)) {
        return Ok((1.0, None));
    }
    Ok((-1.0, None))
}
