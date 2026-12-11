/// URL 질의 값 이스케이프(Go `url.QueryEscape`): `A-Z a-z 0-9 - _ . ~`는 그대로, 공백은 `+`,
/// 나머지 바이트는 `%XX`(대문자).
pub(super) fn query_escape(s: &str) -> String {
    let mut out = String::with_capacity(s.len());
    for b in s.bytes() {
        match b {
            b'A'..=b'Z' | b'a'..=b'z' | b'0'..=b'9' | b'-' | b'_' | b'.' | b'~' => {
                out.push(b as char)
            }
            b' ' => out.push('+'),
            _ => out.push_str(&format!("%{b:02X}")),
        }
    }
    out
}
