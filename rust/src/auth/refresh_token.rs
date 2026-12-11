use std::error::Error;
use std::rc::Rc;

use toulmin::{specs_get, specs_set, Context, Spec};

use super::current_config::current_config;
use super::refresh_token_hash::refresh_token_hash;
use super::sign_token::sign_token;

/// do: `Config::refresh_ttl`로 서명하는 [`issue_token`](super::issue_token)(Go
/// `RefreshToken`). refresh-token, expires-at, hash(토큰의 sha256 hex)를 쓴다. 아무것도
/// 저장하지 않는다. 발급하는 op가 hash와 expires-at을 model로 저장한다.
pub fn refresh_token(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let claims = specs_get(ctx, specs, "claims");
    let cfg = current_config();
    let (token, exp) = sign_token(&cfg, cfg.refresh_ttl, "RefreshTTL", claims.as_deref())?;
    let hash = refresh_token_hash(&token);
    specs_set(ctx, specs, "refresh-token", Rc::new(token))?;
    specs_set(ctx, specs, "expires-at", Rc::new(exp))?;
    specs_set(ctx, specs, "hash", Rc::new(hash))
}
