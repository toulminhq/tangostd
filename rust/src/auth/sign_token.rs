use std::any::Any;
use std::time::{Duration, SystemTime, UNIX_EPOCH};

use jsonwebtoken::{encode, Algorithm, EncodingKey, Header};
use serde_json::Value;

use super::claims_to_map::claims_to_map;
use super::jwt_secret::jwt_secret;
use super::Config;

/// 모든 refresh token의 `typ` claim(Go `refreshTyp`).
pub(super) const REFRESH_TYP: &str = "refresh";

/// claims를 HS256 JWT로 서명한다(Go `signToken`). `exp`는 now + ttl(초), `jti`는 16바이트
/// 난수 hex다. ttl_name은 "not configured" 오류에 쓰는 설정 이름이며 `"RefreshTTL"`이면
/// `typ` = `refresh`도 넣는다. 비밀을 TTL보다 먼저 확인한다. 만료 시각도 돌려준다.
pub(super) fn sign_token(
    cfg: &Config,
    ttl: Duration,
    ttl_name: &str,
    claims: Option<&dyn Any>,
) -> Result<(String, SystemTime), String> {
    let secret = jwt_secret(cfg)?;
    if ttl.is_zero() {
        return Err(format!("auth: {ttl_name} not configured"));
    }
    let mut m = claims_to_map(claims).map_err(|e| format!("auth: marshal claims: {e}"))?;
    let exp = SystemTime::now() + ttl;
    let secs = exp
        .duration_since(UNIX_EPOCH)
        .map_err(|e| e.to_string())?
        .as_secs();
    m.insert("exp".into(), Value::from(secs));
    let mut jti = [0u8; 16];
    rand::fill(&mut jti);
    m.insert("jti".into(), Value::String(hex::encode(jti)));
    if ttl_name == "RefreshTTL" {
        m.insert("typ".into(), Value::String(REFRESH_TYP.into()));
    }
    let key = EncodingKey::from_secret(secret.as_bytes()).map_err(|e| e.to_string())?;
    let signed = encode(&Header::new(Algorithm::HS256), &m, &key).map_err(|e| e.to_string())?;
    Ok((signed, exp))
}
