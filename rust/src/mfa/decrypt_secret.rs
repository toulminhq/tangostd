use aes_gcm::aead::{Aead, Payload};
use aes_gcm::Nonce;
use base64::engine::general_purpose::STANDARD;
use base64::Engine;

use super::consts::ENC_PREFIX;
use super::encrypt_secret::NONCE_SIZE;
use super::new_gcm::new_gcm;
use super::secret_aad::secret_aad;

/// user_id의 `"v1:"` 암호문을 연다(Go `decryptSecret`). 모르는 머리말, 잘못된 base64, 없거나
/// 틀린 키, nonce보다 짧은 암호문, 다른 사용자에 묶인 암호문은 오류다.
pub(super) fn decrypt_secret(
    key_env: &str,
    domain: &str,
    user_id: i64,
    enc: &str,
) -> Result<Vec<u8>, String> {
    let Some(b64) = enc.strip_prefix(ENC_PREFIX) else {
        return Err("mfa: unknown totp secret format".into());
    };
    let data = STANDARD.decode(b64).map_err(|e| e.to_string())?;
    let gcm = new_gcm(key_env, domain)?;
    if data.len() < NONCE_SIZE {
        return Err("mfa: totp secret too short".into());
    }
    let (nonce, sealed) = data.split_at(NONCE_SIZE);
    let nonce: [u8; NONCE_SIZE] = nonce.try_into().map_err(|_| "mfa: totp secret too short")?;
    let aad = secret_aad(domain, user_id);
    gcm.decrypt(
        &Nonce::from(nonce),
        Payload {
            msg: sealed,
            aad: &aad,
        },
    )
    .map_err(|_| "cipher: message authentication failed".to_string())
}
