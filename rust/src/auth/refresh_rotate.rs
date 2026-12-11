use std::error::Error;
use std::rc::Rc;

use serde_json::Value;
use toulmin::{arg, specs_set, Context, Spec};

use super::current_config::current_config;
use super::parse_token::parse_token;
use super::plain_numbers::plain_numbers;
use super::refresh_token_hash::refresh_token_hash;
use super::sign_token::{sign_token, REFRESH_TYP};

/// do: 저장소를 건드리지 않는 refresh 회전(Go `RefreshRotate`). refresh-token을 검증하고(HS256
/// 서명, 만료, `typ` = `refresh`) 같은 claims로 새 access(access_ttl)·refresh(refresh_ttl)
/// 토큰에 서명한다. 다시 서명하기 전에 토큰의 `exp`·`jti`·`typ`는 뺀다.
///
/// claims(`verify_token`과 같은 수 규칙), old-hash(받은 토큰의 sha256 hex), access-token,
/// refresh-token, refresh-hash(새 refresh 토큰의 sha256 hex), expires-at(새 refresh 토큰의
/// 만료)을 쓴다. 폐기 확인과 저장은 호출 op가 model로 한다. 모든 실패는 업무를 멈춘다.
pub fn refresh_rotate(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let token: String = arg(ctx, specs, "refresh-token")?;
    let mut claims = parse_token(&token).map_err(|e| format!("auth: verify refresh token: {e}"))?;
    if claims.get("typ").and_then(Value::as_str) != Some(REFRESH_TYP) {
        return Err("auth: access token used as refresh token".into());
    }
    for k in ["exp", "jti", "typ"] {
        claims.remove(k);
    }
    let cfg = current_config();
    let obj = Value::Object(claims);
    let (access, _) = sign_token(&cfg, cfg.access_ttl, "AccessTTL", Some(&obj))
        .map_err(|e| format!("auth: issue access token: {e}"))?;
    let (refresh, exp) = sign_token(&cfg, cfg.refresh_ttl, "RefreshTTL", Some(&obj))
        .map_err(|e| format!("auth: issue refresh token: {e}"))?;
    specs_set(ctx, specs, "claims", plain_numbers(&obj))?;
    specs_set(ctx, specs, "old-hash", Rc::new(refresh_token_hash(&token)))?;
    specs_set(ctx, specs, "access-token", Rc::new(access))?;
    let refresh_hash = refresh_token_hash(&refresh);
    specs_set(ctx, specs, "refresh-token", Rc::new(refresh))?;
    specs_set(ctx, specs, "refresh-hash", Rc::new(refresh_hash))?;
    specs_set(ctx, specs, "expires-at", Rc::new(exp))
}
