/// part가 비지 않고 base64url 글자만 있는지(Go `isBase64URLPart`). 그러면 tokeninfo
/// 쿼리에 URL 부호화 없이 넣을 수 있다.
pub(super) fn is_base64url_part(part: &str) -> bool {
    !part.is_empty()
        && part
            .bytes()
            .all(|b| b.is_ascii_alphanumeric() || b == b'-' || b == b'_')
}
