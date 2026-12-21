use std::error::Error;
use std::rc::Rc;

use tangine::{arg, Context, Spec};

use super::{from, CTX_KEY};

/// 응답 헤더 하나를 더하는 do(Go `Header`). name과 value(둘 다 string, 필수; name은 비면 안 됨).
/// 값은 쌓이고(Go `http.Header.Add`, 이름은 정규형으로) 앞뒤에 어떤 응답 종류 do가 돌아도 남는다.
pub fn header(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let name: String = arg(ctx, specs, "name")?;
    if name.is_empty() {
        return Err("response: Header: name is empty".into());
    }
    let value: String = arg(ctx, specs, "value")?;
    let mut cur = from(ctx).unwrap_or_default();
    cur.headers
        .entry(canonical_key(&name))
        .or_default()
        .push(value);
    ctx.set(CTX_KEY, Rc::new(cur));
    Ok(())
}

/// Go `textproto.CanonicalMIMEHeaderKey`: 첫 글자와 '-' 뒤 글자는 대문자, 나머지는 소문자.
/// 토큰 문자가 아닌 바이트가 있으면 그대로 둔다.
fn canonical_key(s: &str) -> String {
    let token = |b: u8| b.is_ascii_alphanumeric() || b"!#$%&'*+-.^_`|~".contains(&b);
    if !s.bytes().all(token) {
        return s.to_string();
    }
    let mut upper = true;
    s.chars()
        .map(|c| {
            let out = if upper {
                c.to_ascii_uppercase()
            } else {
                c.to_ascii_lowercase()
            };
            upper = c == '-';
            out
        })
        .collect()
}
