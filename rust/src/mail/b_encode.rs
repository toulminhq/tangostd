use base64::engine::general_purpose::STANDARD;
use base64::Engine;

/// RFC 2047 B 인코딩(Go `mime.BEncoding.Encode("utf-8", s)`): 탭 말고 출력 가능한 ASCII 밖의
/// 글자(CR·LF 포함)가 있을 때만 `=?utf-8?b?...?=`로 바꾼다. 한 encoded-word는 75바이트를
/// 넘지 않게 글자 경계에서 나누고 공백으로 잇는다.
pub(super) fn b_encode(s: &str) -> String {
    if !s.chars().any(|c| !(' '..='~').contains(&c) && c != '\t') {
        return s.to_string();
    }
    const MAX_CONTENT: usize = 75 - "=?utf-8?b?".len() - "?=".len();
    let enc_len = |n: usize| n.div_ceil(3) * 4;
    let mut words = Vec::new();
    let mut start = 0;
    let mut end = 0;
    for (i, c) in s.char_indices() {
        let next = i + c.len_utf8();
        if enc_len(next - start) > MAX_CONTENT {
            words.push(&s[start..end]);
            start = end;
        }
        end = next;
    }
    words.push(&s[start..]);
    words
        .iter()
        .map(|w| format!("=?utf-8?b?{}?=", STANDARD.encode(w)))
        .collect::<Vec<_>>()
        .join(" ")
}
