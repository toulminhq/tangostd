//! 인증 앱(TOTP) 2단계 인증과 백업 코드 do 패키지(Go `mfa` 패키지). TOTP 비밀은 사용자에
//! 묶인 AES-256-GCM 암호문으로 저장하게 하고, 통과한 시간 칸(step)을 내어 재사용을 막는다.
//! 백업 코드도 사용자에 묶인 HMAC으로만 저장한다. 모든 함수가 `key-env`(64자리 hex 마스터
//! 키를 담은 환경 변수 이름)와 `domain`(키 분리 이름)을 받는다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::{Func, FuncEntry, Registry};

mod backup_hash;
mod check_totp;
mod consts;
mod decrypt_secret;
mod encodings;
mod encrypt_secret;
mod generate_backup_codes;
mod hash_backup_code;
mod key_inputs;
mod master_key;
mod match_step;
mod new_gcm;
mod new_totp_secret;
mod normalize_backup_code;
mod now;
mod secret_aad;
mod sub_key;
mod totp_code;
mod url_escape;

pub use check_totp::check_totp;
pub use generate_backup_codes::generate_backup_codes;
pub use hash_backup_code::hash_backup_code;
pub use new_totp_secret::new_totp_secret;

#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`).
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
        (
            "NewTotpSecret",
            FuncEntry {
                func: Func::Do(new_totp_secret),
                usage: "
in:
  user-id: int64
  account-name: string
  issuer: string
  key-env: string
  domain: string
out:
  secret: string
  secret-enc: string
  otpauth-uri: string
",
            },
        ),
        (
            "CheckTotp",
            FuncEntry {
                func: Func::Do(check_totp),
                usage: "
in:
  user-id: int64
  secret-enc: string
  code: string
  last-used-step: int64
  key-env: string
  domain: string
out:
  failed: bool
  step: int64
",
            },
        ),
        (
            "GenerateBackupCodes",
            FuncEntry {
                func: Func::Do(generate_backup_codes),
                usage: "
in:
  user-id: int64
  key-env: string
  domain: string
out:
  codes: \"[]string\"
  hashes: \"[]string\"
",
            },
        ),
        (
            "HashBackupCode",
            FuncEntry {
                func: Func::Do(hash_backup_code),
                usage: "
in:
  user-id: int64
  code: string
  key-env: string
  domain: string
out:
  hash: string
",
            },
        ),
    ]))
});
