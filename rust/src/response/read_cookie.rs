use std::error::Error;
use std::rc::Rc;

use tangine::{arg, opt_arg, Context, Spec};

use super::opt_bool::opt_bool;
use super::opt_strings::opt_strings;
use super::parse_same_site::parse_same_site;
use super::{Cookie, SameSite};

/// Cookie의 입력을 안전한 기본값으로 읽는다: name(필수, 비면 안 됨), value, path(기본 "/"),
/// domain, max-age, secure와 http-only(기본 true), same-site(기본 lax). SameSite=None은
/// Secure가 있어야 한다.
pub(super) fn read_cookie(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<Cookie, Box<dyn Error>> {
    let (name, path, domain) = cookie_scope(ctx, specs, "Cookie")?;
    let [value, same_site] = opt_strings(ctx, specs, ["value", "same-site"])?;
    let max_age: i64 = opt_arg(ctx, specs, "max-age")?;
    let secure = opt_bool(ctx, specs, "secure", true)?;
    let http_only = opt_bool(ctx, specs, "http-only", true)?;
    let same_site = parse_same_site(&same_site)?;
    if same_site == SameSite::None && !secure {
        return Err("response: Cookie: same-site none needs secure".into());
    }
    Ok(Cookie {
        name,
        value,
        path,
        domain,
        max_age,
        secure,
        http_only,
        same_site,
    })
}

pub(super) fn cookie_scope(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
    op: &str,
) -> Result<(String, String, String), Box<dyn Error>> {
    let name: String = arg(ctx, specs, "name")?;
    if name.is_empty() {
        return Err(format!("response: {op}: name is empty").into());
    }
    let [path, domain] = opt_strings(ctx, specs, ["path", "domain"])?;
    Ok((
        name,
        if path.is_empty() { "/".into() } else { path },
        domain,
    ))
}
