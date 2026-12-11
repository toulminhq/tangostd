use toulmin::Context;

use super::claims_fact::claims_fact;

/// tokeninfo exp 클레임(문자열인 Unix 초, 공백은 뗀다)을 읽는다(Go `claimsExp`). 읽히지
/// 않으면 None.
pub(super) fn claims_exp(ctx: &dyn Context) -> Option<i64> {
    claims_fact(ctx, "exp").trim().parse().ok()
}
