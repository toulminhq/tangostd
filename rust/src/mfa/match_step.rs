use super::totp_code::totp_code;

/// cur-1..cur+1 칸을 보되 last_used 이하 칸(재사용)은 건너뛰고 상수 시간으로 비교한다(Go
/// `matchStep`). 맞은 마지막 칸, 없으면 -1을 돌려준다.
pub(super) fn match_step(key: &[u8], code: &str, cur: i64, last_used: i64) -> i64 {
    let mut matched = -1;
    for step in cur - 1..=cur + 1 {
        if step <= last_used {
            continue;
        }
        if constant_time_eq(totp_code(key, step).as_bytes(), code.as_bytes()) {
            matched = step;
        }
    }
    matched
}

/// Go `subtle.ConstantTimeCompare(a, b) == 1`. 길이가 다르면 곧바로 false다.
fn constant_time_eq(a: &[u8], b: &[u8]) -> bool {
    a.len() == b.len() && a.iter().zip(b).fold(0u8, |acc, (x, y)| acc | (x ^ y)) == 0
}
