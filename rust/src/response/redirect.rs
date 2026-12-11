use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, opt_arg, Context, Spec};

use super::is_redirect_status::is_redirect_status;
use super::set_kind::set_kind;
use super::{Kind, Value};

/// location(string, 필수, 비면 안 됨)으로 보내는 리다이렉트 응답 do(Go `Redirect`). status는
/// int64, 선택: 301, 302, 303, 307, 308, 기본 302:
///
/// ```text
/// {location: 맥락["url"], status: 303} 로 `response`.`Redirect` 한다
/// ```
pub fn redirect(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let location: String = arg(ctx, specs, "location")?;
    if location.is_empty() {
        return Err("response: Redirect: location is empty".into());
    }
    let mut status: i64 = opt_arg(ctx, specs, "status")?;
    if status == 0 {
        status = 302;
    }
    if !is_redirect_status(status) {
        return Err(format!(
            "response: Redirect: status {status} is not 301, 302, 303, 307 or 308"
        )
        .into());
    }
    set_kind(
        ctx,
        Value {
            kind: Kind::Redirect,
            status,
            location,
            ..Default::default()
        },
    );
    Ok(())
}
