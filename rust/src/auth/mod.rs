//! 비밀번호 해싱·검증, 불투명 토큰, JWT(HS256) 발급·검증, refresh token 회전·해시(Go `auth`
//! 패키지). DB에 접근하지 않고 저장소를 주입받지도 않는다. refresh token 해시의 저장·폐기는
//! 호출하는 TANGDOWN op가 model로 한다. 설정은 [`configure`]로 한다.
//!
//! Go의 gin 쿠키 도우미(`SetAuthCookies`, `ClearAuthCookies`, `ExtractAccessFromCookie`,
//! `ExtractRefreshFromCookie`)와 `CookieAttrs`는 옮기지 않았다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::{Func, FuncEntry, Registry};

mod claims_to_map;
mod config;
mod configure;
mod current_config;
mod dummy_hash;
mod errors;
mod generate_reset_token;
mod hash_password;
mod hash_refresh_token;
mod issue_token;
mod jwt_secret;
mod new_opaque_token;
mod parse_token;
mod plain_numbers;
mod refresh_rotate;
mod refresh_token;
mod refresh_token_hash;
mod sign_token;
mod verify_password;
mod verify_token;

pub use config::Config;
pub use configure::configure;
pub use dummy_hash::DUMMY_HASH;
pub use errors::ERR_NO_PASSWORD_HASH;
pub use generate_reset_token::generate_reset_token;
pub use hash_password::hash_password;
pub use hash_refresh_token::hash_refresh_token;
pub use issue_token::issue_token;
pub use new_opaque_token::new_opaque_token;
pub use refresh_rotate::refresh_rotate;
pub use refresh_token::refresh_token;
pub use verify_password::verify_password;
pub use verify_token::verify_token;

#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`).
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
        (
            "HashPassword",
            FuncEntry {
                func: Func::Do(hash_password),
                usage: "
in:
  password: string
out:
  hashed-password: string
",
            },
        ),
        (
            "VerifyPassword",
            FuncEntry {
                func: Func::Rule(verify_password),
                usage: "
in:
  password-hash: string
  password: string
",
            },
        ),
        (
            "GenerateResetToken",
            FuncEntry {
                func: Func::Do(generate_reset_token),
                usage: "
out:
  token: string
  hash: string
",
            },
        ),
        (
            "NewOpaqueToken",
            FuncEntry {
                func: Func::Do(new_opaque_token),
                usage: "
out:
  token: string
  hash: string
",
            },
        ),
        (
            "IssueToken",
            FuncEntry {
                func: Func::Do(issue_token),
                usage: "
in:
  claims: any
out:
  access-token: string
  expires-at: time.Time
",
            },
        ),
        (
            "RefreshToken",
            FuncEntry {
                func: Func::Do(refresh_token),
                usage: "
in:
  claims: any
out:
  refresh-token: string
  expires-at: time.Time
  hash: string
",
            },
        ),
        (
            "HashRefreshToken",
            FuncEntry {
                func: Func::Do(hash_refresh_token),
                usage: "
in:
  token: string
out:
  hash: string
",
            },
        ),
        (
            "VerifyToken",
            FuncEntry {
                func: Func::Do(verify_token),
                usage: "
in:
  token: string
out:
  claims: map[string]any
",
            },
        ),
        (
            "RefreshRotate",
            FuncEntry {
                func: Func::Do(refresh_rotate),
                usage: "
in:
  refresh-token: string
out:
  claims: map[string]any
  old-hash: string
  access-token: string
  refresh-token: string
  refresh-hash: string
  expires-at: time.Time
",
            },
        ),
    ]))
});
