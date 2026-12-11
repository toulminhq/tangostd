/// `s`가 Location을 갖는 리다이렉트 상태(301, 302, 303, 307, 308)인지.
pub(super) fn is_redirect_status(s: i64) -> bool {
    matches!(s, 301 | 302 | 303 | 307 | 308)
}
