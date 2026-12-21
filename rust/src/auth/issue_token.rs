use std::error::Error;
use std::rc::Rc;

use tangine::{specs_get, specs_set, Context, Spec};

use super::current_config::current_config;
use super::sign_token::sign_token;

/// do: 입력 claims(선택, JSON 객체가 되는 값; 없으면 빈 claims)에 `exp` = now +
/// `Config::access_ttl`을 더해 HS256 액세스 토큰에 서명하고 access-token과 expires-at
/// (`SystemTime`, `exp`와 같은 시각)을 쓴다(Go `IssueToken`). 비밀은 매번 환경 변수에서
/// 읽는다. secret_env 미설정, 빈 비밀, access_ttl 0, JSON 객체가 아닌 claims는 오류다.
pub fn issue_token(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let claims = specs_get(ctx, specs, "claims");
    let cfg = current_config();
    let (token, exp) = sign_token(&cfg, cfg.access_ttl, "AccessTTL", claims.as_deref())?;
    specs_set(ctx, specs, "access-token", Rc::new(token))?;
    specs_set(ctx, specs, "expires-at", Rc::new(exp))
}
