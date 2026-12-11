/// 사용자 ID를 [0.0, 1.0)의 결정적 값으로 바꾼다(Go `hashPercentage`: FNV-1a 32비트 / 2^32).
pub(super) fn hash_percentage(user_id: &str) -> f64 {
    let mut h: u32 = 0x811c_9dc5;
    for b in user_id.bytes() {
        h ^= u32::from(b);
        h = h.wrapping_mul(0x0100_0193);
    }
    f64::from(h) / 4_294_967_296.0
}
