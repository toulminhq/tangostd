use super::consts::MAX_TOKEN_LEN;
use super::is_base64url_part::is_base64url_part;

/// token이 1..4096바이트이고 점으로 나뉜 base64url 조각 셋인지(Go `isJWTShape`). 아니면
/// Google을 부르기 전에 거절한다.
pub(super) fn is_jwt_shape(token: &str) -> bool {
    if token.is_empty() || token.len() > MAX_TOKEN_LEN || token.matches('.').count() != 2 {
        return false;
    }
    token.split('.').all(is_base64url_part)
}
