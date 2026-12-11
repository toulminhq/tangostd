use std::error::Error;
use std::rc::Rc;

use base64::engine::general_purpose::STANDARD;
use base64::Engine;
use toulmin::{arg, specs_set, Context, Spec};

use super::aes_gcm_key::{Gcm, NONCE_SIZE};

/// AES-GCM 암호문을 복호화하는 do(Go `Decrypt`). ciphertext(`encrypt`가 쓰는 base64(nonce ||
/// sealed) 꼴)와 key(hex)를 읽어 plaintext를 쓴다. base64·hex 오류, 잘못된 키 길이,
/// "ciphertext too short", GCM 인증 실패(변조나 다른 키)는 오류다. 평문이 UTF-8이 아니면 잃는
/// 변환으로 읽는다(Go `string`은 검사하지 않는다).
pub fn decrypt(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let ciphertext: String = arg(ctx, specs, "ciphertext")?;
    let key: String = arg(ctx, specs, "key")?;
    let data = STANDARD
        .decode(ciphertext)
        .map_err(|e| format!("illegal base64 data: {e}"))?;
    let gcm = Gcm::from_hex(&key)?;
    if data.len() < NONCE_SIZE {
        return Err("ciphertext too short".into());
    }
    let plaintext = gcm.open(&data[..NONCE_SIZE], &data[NONCE_SIZE..])?;
    specs_set(
        ctx,
        specs,
        "plaintext",
        Rc::new(String::from_utf8_lossy(&plaintext).into_owned()),
    )
}
