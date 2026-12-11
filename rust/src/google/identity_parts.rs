/// sub(앞뒤 공백 뗌), email(앞뒤 공백 뗌, 소문자), email의 마지막 `@` 위치를
/// 돌려준다(Go `identityParts`). sub가 비지 않고 email에 local part와 도메인이 있으며 둘 다
/// 255바이트 이하일 때만 ok가 true다.
pub(super) fn identity_parts(sub: &str, email: &str) -> (String, String, Option<usize>, bool) {
    let sub = sub.trim().to_string();
    let email = email.trim().to_lowercase();
    let at = email.rfind('@');
    let ok = !sub.is_empty()
        && at.is_some_and(|i| i > 0 && i < email.len() - 1)
        && email.len() <= 255
        && sub.len() <= 255;
    (sub, email, at, ok)
}
