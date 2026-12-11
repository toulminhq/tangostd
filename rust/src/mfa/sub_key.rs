use hmac::{Hmac, KeyInit, Mac};
use sha2::Sha256;

use super::master_key::master_key;

/// 용도별 키: HMAC-SHA256(마스터 키, domain + " mfa " + purpose)(Go `subKey`). 용도는
/// `"totp-secret v1"`(비밀 암호화)과 `"backup-code v1"`(백업 코드 해시)이다.
pub(super) fn sub_key(key_env: &str, domain: &str, purpose: &str) -> Result<Vec<u8>, String> {
    let k = master_key(key_env)?;
    let mut m = <Hmac<Sha256>>::new_from_slice(&k).map_err(|e| e.to_string())?;
    m.update(format!("{domain} mfa {purpose}").as_bytes());
    Ok(m.finalize().into_bytes().to_vec())
}
