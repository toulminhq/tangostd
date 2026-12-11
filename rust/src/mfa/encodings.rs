//! TOTP 비밀(RFC 4648 base32, 채움 없음)과 백업 코드(소문자 base32, 채움 없음)의
//! 부호화(Go `b32`, `lowerB32`).

const UPPER: &[u8; 32] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";
const LOWER: &[u8; 32] = b"abcdefghijklmnopqrstuvwxyz234567";

/// 인증 앱용 base32(대문자, 채움 없음)(Go `b32.EncodeToString`).
pub(super) fn b32(data: &[u8]) -> String {
    encode(UPPER, data)
}

/// 백업 코드용 소문자 base32(채움 없음)(Go `lowerB32.EncodeToString`).
pub(super) fn lower_b32(data: &[u8]) -> String {
    encode(LOWER, data)
}

fn encode(alphabet: &[u8; 32], data: &[u8]) -> String {
    let mut out = String::with_capacity(data.len().div_ceil(5) * 8);
    let (mut buf, mut bits) = (0u32, 0u32);
    for &b in data {
        buf = (buf << 8) | b as u32;
        bits += 8;
        while bits >= 5 {
            bits -= 5;
            out.push(alphabet[((buf >> bits) & 31) as usize] as char);
        }
    }
    if bits > 0 {
        out.push(alphabet[((buf << (5 - bits)) & 31) as usize] as char);
    }
    out
}
