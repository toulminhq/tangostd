//! 암호 do·rule: AES-GCM 암복호화, TOTP 생성·검증, 토큰 해시(Go `crypto` 패키지).

// 규약대로 rule 서명을 풀어 쓰므로 끈다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::{Func, FuncEntry, Registry};

mod aes_gcm_key;
mod decrypt;
mod encrypt;
mod generate_otp;
mod hash_token;
mod verify_otp;

pub use decrypt::decrypt;
pub use encrypt::encrypt;
pub use generate_otp::generate_otp;
pub use hash_token::hash_token;
pub use verify_otp::verify_otp;

#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`).
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
        (
            "Decrypt",
            FuncEntry {
                func: Func::Do(decrypt),
                usage: "
in:
  ciphertext: string
  key: string
out:
  plaintext: string
",
            },
        ),
        (
            "Encrypt",
            FuncEntry {
                func: Func::Do(encrypt),
                usage: "
in:
  plaintext: string
  key: string
out:
  ciphertext: string
",
            },
        ),
        (
            "GenerateOTP",
            FuncEntry {
                func: Func::Do(generate_otp),
                usage: "
in:
  issuer: string
  account-name: string
out:
  secret: string
  url: string
",
            },
        ),
        (
            "HashToken",
            FuncEntry {
                func: Func::Do(hash_token),
                usage: "
in:
  token: string
out:
  hash: string
",
            },
        ),
        (
            "VerifyOTP",
            FuncEntry {
                func: Func::Rule(verify_otp),
                usage: "
in:
  code: string
  secret: string
",
            },
        ),
    ]))
});
