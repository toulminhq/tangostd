use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, Spec};

/// do: token의 sha256 hex를 hash에 쓴다(Go `HashRefreshToken`). `refresh_token`·
/// `refresh_rotate`가 내는 hash·refresh-hash·old-hash와 같은 값이다. 저장소는 건드리지
/// 않는다. Logout op가 받은 refresh token을 이것으로 해시해 model로 폐기한다.
pub fn hash_refresh_token(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    crate::crypto::hash_token(ctx, specs)
}
