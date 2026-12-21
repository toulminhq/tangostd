use std::error::Error;
use std::rc::Rc;

use tangine::{arg, specs_set, Context, Spec};

use super::check_claims::check_claims;
use crate::errors;
use crate::internal::AnyMap;

/// do(Go `ValidateClaims`). 입력: tokeninfo(fetch_tokeninfo의 AnyMap)와 client-id-env(OAuth
/// 클라이언트 ID를 담은 환경 변수 이름; 부를 때마다 읽고, 없으면 모든 토큰을 거절).
/// google에 sub(계정 식별자 — email이 아님), email(소문자), display-name을 담은 AnyMap을
/// 쓴다. check_claims의 검사에 걸린 클레임은 401 `errors::ServiceError`, 없거나 타입이 틀린
/// 입력은 일반 오류다. 환경과 시계만 읽는다.
pub fn validate_claims(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let info: AnyMap = arg(ctx, specs, "tokeninfo")?;
    let env_name: String = arg(ctx, specs, "client-id-env")?;
    let client_id = std::env::var(&env_name).unwrap_or_default();
    let identity =
        check_claims(&info, client_id.trim()).map_err(|e| errors::wrap(401, "", "", e))?;
    specs_set(ctx, specs, "google", Rc::new(identity))
}
