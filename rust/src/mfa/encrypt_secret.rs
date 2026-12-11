use aes_gcm::aead::{Aead, Payload};
use aes_gcm::Nonce;
use base64::engine::general_purpose::STANDARD;
use base64::Engine;

use super::consts::ENC_PREFIX;
use super::new_gcm::new_gcm;
use super::secret_aad::secret_aad;

/// GCM nonce 길이(바이트).
pub(super) const NONCE_SIZE: usize = 12;

/// raw를 새 난수 nonce와 사용자 AAD로 봉하고 `"v1:"` + base64(nonce ‖ 암호문+태그)를
/// 돌려준다(Go `encryptSecret`).
pub(super) fn encrypt_secret(
    key_env: &str,
    domain: &str,
    user_id: i64,
    raw: &[u8],
) -> Result<String, String> {
    let gcm = new_gcm(key_env, domain)?;
    let mut nonce = [0u8; NONCE_SIZE];
    rand::fill(&mut nonce);
    let aad = secret_aad(domain, user_id);
    let sealed = gcm
        .encrypt(
            &Nonce::from(nonce),
            Payload {
                msg: raw,
                aad: &aad,
            },
        )
        .map_err(|e| e.to_string())?;
    let mut data = nonce.to_vec();
    data.extend_from_slice(&sealed);
    Ok(format!("{ENC_PREFIX}{}", STANDARD.encode(data)))
}
