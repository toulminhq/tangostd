//! Google 로그인 do 패키지(Go `google` 패키지). fetch_tokeninfo가 ID 토큰을 Google
//! tokeninfo에 물어 서명·만료를 확인받고, validate_claims가 클레임(aud, iss, exp,
//! email_verified, sub, email)을 검사해 신원을 낸다. 클레임 검사는 tangine 그래프다.
//!
//! Go `Init(*http.Client)`는 옮기지 않았다. 요청은 패키지 안의 ureq Agent(5초 상한)로 보낸다.

use std::collections::BTreeMap;
use std::sync::LazyLock;

use tangine::{Func, FuncEntry, Registry};

mod allowed_tokeninfo_url;
mod base_url;
mod check_claims;
mod claim;
mod claims_exp;
mod claims_fact;
mod claims_graph;
mod consts;
mod fetch_tokeninfo;
mod first_rebuttal;
mod get_tokeninfo;
mod identity_parts;
mod is_base64url_part;
mod is_jwt_shape;
mod rule_audience_mismatch;
mod rule_email_not_verified;
mod rule_google_vouches;
mod rule_invalid_exp;
mod rule_missing_identity;
mod rule_token_expired;
mod rule_unexpected_issuer;
mod tokeninfo;
mod validate_claims;

pub use fetch_tokeninfo::fetch_tokeninfo;
pub use validate_claims::validate_claims;

#[cfg(test)]
mod tests;

/// TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수(Go `Funcs`).
pub static FUNCS: LazyLock<Registry> = LazyLock::new(|| {
    Registry(BTreeMap::from([
        (
            "FetchTokeninfo",
            FuncEntry {
                func: Func::Do(fetch_tokeninfo),
                usage: "
in:
  id-token: string
  base-url-env: string
out:
  tokeninfo: map[string]any
",
            },
        ),
        (
            "ValidateClaims",
            FuncEntry {
                func: Func::Do(validate_claims),
                usage: "
in:
  tokeninfo: map[string]any
  client-id-env: string
out:
  google: map[string]any
",
            },
        ),
    ]))
});
