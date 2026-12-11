use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, opt_arg, specs_set, Context, Spec};

use super::base_url::base_url;
use super::get_tokeninfo::get_tokeninfo;
use super::is_jwt_shape::is_jwt_shape;
use crate::errors;
use crate::internal::AnyMap;

/// do(Go `FetchTokeninfo`). 입력: id-token(Google Identity Services가 준 것)과 선택 입력
/// base-url-env(https://oauth2.googleapis.com 대신 쓸 주소를 담은 환경 변수 이름; 로컬 모의
/// 서버용, https이거나 루프백 호스트의 http만). JWT 꼴이 아닌 토큰은 요청 없이 거절한다.
/// tokeninfo에 문자열 클레임 iss, aud, sub, email, email-verified, exp, name을 담은 AnyMap을
/// 검사하지 않고 쓴다(검사는 validate_claims). 잘못된 토큰이나 실패한 조회는 401
/// `errors::ServiceError`, 없거나 타입이 틀린 입력은 일반 오류다. 요청 시간 상한은 5초다.
pub fn fetch_tokeninfo(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let token: String = arg(ctx, specs, "id-token")?;
    let env_name: String = opt_arg(ctx, specs, "base-url-env")?;
    if !is_jwt_shape(&token) {
        return Err(Box::new(errors::wrap(
            401,
            "",
            "",
            "google id token: malformed".into(),
        )));
    }
    let info = get_tokeninfo(&base_url(&env_name), &token)
        .map_err(|e| errors::wrap(401, "", "", e.into()))?;
    let s = |v: String| -> Rc<dyn Any> { Rc::new(v) };
    let m: AnyMap = [
        ("iss", s(info.iss)),
        ("aud", s(info.aud)),
        ("sub", s(info.sub)),
        ("email", s(info.email)),
        ("email-verified", s(info.email_verified)),
        ("exp", s(info.exp)),
        ("name", s(info.name)),
    ]
    .into_iter()
    .map(|(k, v)| (k.to_string(), v))
    .collect();
    specs_set(ctx, specs, "tokeninfo", Rc::new(m))
}
