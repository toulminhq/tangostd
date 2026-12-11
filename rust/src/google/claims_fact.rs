use toulmin::Context;

use super::claim::claim;
use crate::internal::AnyMap;

/// check_claims가 클레임 그래프 문맥의 `"tokeninfo"`에 넣은 맵에서 문자열 클레임 하나를
/// 읽는다(없으면 "")(Go `claimsFact`).
pub(super) fn claims_fact(ctx: &dyn Context, key: &str) -> String {
    match ctx.get("tokeninfo") {
        Some(v) => v
            .downcast_ref::<AnyMap>()
            .map(|m| claim(m, key))
            .unwrap_or_default(),
        None => String::new(),
    }
}
