//! otpauth URI를 만드는 Go `net/url` 이스케이프(Go `url.PathEscape`, `url.QueryEscape`).

fn unreserved(b: u8) -> bool {
    b.is_ascii_alphanumeric() || matches!(b, b'-' | b'_' | b'.' | b'~')
}

/// 경로 조각 이스케이프(Go `url.PathEscape`): 예약되지 않은 글자와 `$&+:=@`는 그대로 둔다.
pub(super) fn path_escape(s: &str) -> String {
    escape(s, |b| unreserved(b) || b"$&+:=@".contains(&b), false)
}

/// 쿼리 성분 이스케이프(Go `url.QueryEscape`): 공백은 `+`.
pub(super) fn query_escape(s: &str) -> String {
    escape(s, unreserved, true)
}

fn escape(s: &str, keep: impl Fn(u8) -> bool, space_plus: bool) -> String {
    let mut out = String::with_capacity(s.len());
    for &b in s.as_bytes() {
        if keep(b) {
            out.push(b as char);
        } else if space_plus && b == b' ' {
            out.push('+');
        } else {
            out.push_str(&format!("%{b:02X}"));
        }
    }
    out
}
