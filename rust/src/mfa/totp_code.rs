use hmac::{Hmac, KeyInit, Mac};
use sha1::Sha1;

/// HOTP(key, step)을 6자리 십진수로 자른다(Go `totpCode`).
pub(super) fn totp_code(key: &[u8], step: i64) -> String {
    let mut m = <Hmac<Sha1>>::new_from_slice(key).expect("HMAC takes any key length");
    m.update(&(step as u64).to_be_bytes());
    let sum = m.finalize().into_bytes();
    let off = (sum[sum.len() - 1] & 0x0f) as usize;
    let bin =
        u32::from_be_bytes([sum[off], sum[off + 1], sum[off + 2], sum[off + 3]]) & 0x7fff_ffff;
    format!("{:06}", bin % 1_000_000)
}
