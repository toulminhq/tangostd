use hmac::{Hmac, KeyInit, Mac};
use sha2::Sha256;

/// 정규화한 백업 코드를 사용자에 묶는다: hex(HMAC-SHA256(key, "<user_id>:<normalized>"))
/// (Go `backupHash`).
pub(super) fn backup_hash(key: &[u8], user_id: i64, normalized: &str) -> String {
    let mut m = <Hmac<Sha256>>::new_from_slice(key).expect("HMAC takes any key length");
    m.update(format!("{user_id}:{normalized}").as_bytes());
    hex::encode(m.finalize().into_bytes())
}
