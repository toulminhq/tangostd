use std::error::Error;

use super::SameSite;

/// same-site 입력을 [`SameSite`]로 바꾼다. 대소문자는 가리지 않고 빈 값은 Lax다.
pub(super) fn parse_same_site(s: &str) -> Result<SameSite, Box<dyn Error>> {
    match s.to_lowercase().as_str() {
        "" | "lax" => Ok(SameSite::Lax),
        "strict" => Ok(SameSite::Strict),
        "none" => Ok(SameSite::None),
        _ => Err(format!("response: Cookie: same-site {s:?} is not lax, strict or none").into()),
    }
}
