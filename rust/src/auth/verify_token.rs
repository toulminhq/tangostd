use std::error::Error;
use std::rc::Rc;

use serde_json::Value;
use toulmin::{arg, specs_set, Context, Spec};

use super::parse_token::parse_token;
use super::plain_numbers::plain_numbers;
use super::sign_token::REFRESH_TYP;

/// do: token을 HS256 서명·만료 JWT로 검증하고 claim 집합을 claims(`AnyMap`)로 쓴다(Go
/// `VerifyToken`). JSON 수는 정수면 `i64`(2^53을 넘는 ID도 정확히), 아니면 `f64`다. HS256
/// 말고 다른 alg, 잘못된 서명, 만료, `exp` 없음, refresh token(`typ` = `refresh`), 비밀 없음은
/// 오류이며 업무를 멈춘다(부르는 쪽은 401로 바꾼다).
pub fn verify_token(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let token: String = arg(ctx, specs, "token")?;
    let claims = parse_token(&token)?;
    if claims.get("typ").and_then(Value::as_str) == Some(REFRESH_TYP) {
        return Err("auth: refresh token used as access token".into());
    }
    specs_set(ctx, specs, "claims", plain_numbers(&Value::Object(claims)))
}
