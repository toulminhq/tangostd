use jsonwebtoken::{decode, Algorithm, DecodingKey, Validation};
use serde_json::{Map, Value};

use super::current_config::current_config;
use super::jwt_secret::jwt_secret;

/// token을 HS256 JWT로 검증하고 claim 집합을 돌려준다(Go `parseToken`). 정수는 정수 그대로
/// 남는다. HS256만 받으므로 다른 alg와 `alg=none`은 열쇠를 보기 전에 거절된다. `exp`가 없는
/// 토큰도 거절한다. Go jwt/v5처럼 허용 오차(leeway)는 0이고 `aud`는 검사하지 않는다.
pub(super) fn parse_token(token: &str) -> Result<Map<String, Value>, String> {
    let secret = jwt_secret(&current_config())?;
    let key = DecodingKey::from_secret(secret.as_bytes()).map_err(|e| e.to_string())?;
    let mut v = Validation::new(Algorithm::HS256);
    v.leeway = 0;
    v.validate_aud = false;
    v.validate_nbf = true;
    v.set_required_spec_claims(&["exp"]);
    decode::<Map<String, Value>>(token, &key, &v)
        .map(|d| d.claims)
        .map_err(|e| e.to_string())
}
