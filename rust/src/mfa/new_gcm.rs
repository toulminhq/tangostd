use aes_gcm::{Aes256Gcm, KeyInit};

use super::sub_key::sub_key;

/// `"totp-secret v1"` 하위 키로 AES-256-GCM을 만든다(Go `newGCM`). 32바이트 HMAC-SHA256
/// 합은 늘 올바른 AES-256 키이므로 키 오류는 마스터 키 오류뿐이다.
pub(super) fn new_gcm(key_env: &str, domain: &str) -> Result<Aes256Gcm, String> {
    let k = sub_key(key_env, domain, "totp-secret v1")?;
    Aes256Gcm::new_from_slice(&k).map_err(|e| e.to_string())
}
