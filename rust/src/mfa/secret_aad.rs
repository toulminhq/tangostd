/// 암호화한 비밀을 사용자에 묶는 AAD(Go `secretAAD`). 다른 사용자 행으로 옮긴 암호문은
/// 풀리지 않는다.
pub(super) fn secret_aad(domain: &str, user_id: i64) -> Vec<u8> {
    format!("{domain}-totp-secret:{user_id}").into_bytes()
}
