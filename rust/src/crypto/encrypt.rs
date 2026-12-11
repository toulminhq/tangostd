use std::error::Error;
use std::rc::Rc;

use base64::engine::general_purpose::STANDARD;
use base64::Engine;
use toulmin::{arg, specs_set, Context, Spec};

use super::aes_gcm_key::{Gcm, NONCE_SIZE};

/// 평문을 AES-GCM으로 암호화하는 do(Go `Encrypt`). plaintext와 key(32바이트 키를 hex로, 64자;
/// Go처럼 16·24바이트 키도 받는다)를 읽어 ciphertext = base64(nonce || sealed)를 쓴다. GCM
/// 넌스는 부를 때마다 OS 난수에서 뽑는다. hex가 잘못됐거나 AES 키 길이가 아니면 오류다.
pub fn encrypt(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let plaintext: String = arg(ctx, specs, "plaintext")?;
    let key: String = arg(ctx, specs, "key")?;
    let gcm = Gcm::from_hex(&key)?;
    let mut nonce = [0u8; NONCE_SIZE];
    rand::fill(&mut nonce);
    let mut out = nonce.to_vec();
    out.extend(gcm.seal(&nonce, plaintext.as_bytes())?);
    specs_set(ctx, specs, "ciphertext", Rc::new(STANDARD.encode(out)))
}
