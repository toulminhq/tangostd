use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, Context, Spec};

use super::add_cookie::add_cookie;
use super::opt_strings::opt_strings;
use super::{Cookie, SameSite};

/// 쿠키 name을 지우는 Set-Cookie(max_age -1, Max-Age=0으로 쓴다)를 더하는 do(Go `ClearCookie`).
/// 브라우저는 이름, 경로, 도메인으로 맞추므로 쿠키를 둘 때의 path(기본 "/")와 domain을 준다.
/// Secure, HttpOnly, SameSite=Lax는 `cookie`의 기본값과 같다.
///
/// ```text
/// {name: "sid"} 로 `response`.`ClearCookie` 한다
/// ```
pub fn clear_cookie(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let name: String = arg(ctx, specs, "name")?;
    if name.is_empty() {
        return Err("response: ClearCookie: name is empty".into());
    }
    let [path, domain] = opt_strings(ctx, specs, ["path", "domain"])?;
    add_cookie(
        ctx,
        Cookie {
            name,
            path: if path.is_empty() { "/".into() } else { path },
            domain,
            max_age: -1,
            secure: true,
            http_only: true,
            same_site: SameSite::Lax,
            ..Default::default()
        },
    );
    Ok(())
}
