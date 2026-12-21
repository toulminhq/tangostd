use std::error::Error;
use std::rc::Rc;

use tangine::{arg, Context, Spec};

/// 모든 mfa 함수가 같이 받는 입력을 읽는다(Go `keyInputs`): key-env(64자 hex 마스터 키를
/// 담은 환경 변수 이름)와 domain(이 앱의 하위 키·AAD를 다른 앱과 가르는 이름).
pub(super) fn key_inputs(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(String, String), Box<dyn Error>> {
    let key_env: String = arg(ctx, specs, "key-env")?;
    let domain: String = arg(ctx, specs, "domain")?;
    Ok((key_env, domain))
}
