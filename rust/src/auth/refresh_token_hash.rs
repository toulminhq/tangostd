use sha2::{Digest, Sha256};

/// refresh token 글의 sha256 hex(소문자 64자)(Go `refreshTokenHash`). 호출 op가 평문 대신
/// model로 저장하는 값이다.
pub(super) fn refresh_token_hash(token: &str) -> String {
    hex::encode(Sha256::digest(token.as_bytes()))
}
