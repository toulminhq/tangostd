/// `s`를 UTF-8 글자를 쪼개지 않고 최대 `max`바이트로 자른다(Go `truncateUTF8`).
pub(super) fn truncate_utf8(s: &str, max: usize) -> &str {
    if s.len() <= max {
        return s;
    }
    let mut end = max;
    while !s.is_char_boundary(end) {
        end -= 1;
    }
    &s[..end]
}
