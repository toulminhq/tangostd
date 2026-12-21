use std::cell::RefCell;

use tangine::Graph;

use super::rule_audience_mismatch::audience_mismatch;
use super::rule_email_not_verified::email_not_verified;
use super::rule_google_vouches::google_vouches;
use super::rule_invalid_exp::invalid_exp;
use super::rule_missing_identity::missing_identity;
use super::rule_token_expired::token_expired;
use super::rule_unexpected_issuer::unexpected_issuer;

thread_local! {
    /// check_claims가 평가하는 클레임 판단(Go `claimsGraph`). tangine Graph는 스레드 사이에
    /// 나눌 수 없어 스레드마다 하나를 두며, 시험이 평가가 실패하는 그래프로 바꿀 수 있다.
    pub(super) static CLAIMS_GRAPH: RefCell<Graph> = RefCell::new(new_claims_graph());
}

/// 클레임 판단을 선언한다(Go `newClaimsGraph`): Google이 보증한 신원(google_vouches)은 반박
/// 규칙이 반박하지 않으면 받는다. 반박 규칙은 보고 순서로 선언한다. 여럿이 성립하면
/// check_claims는 첫 것을 보고한다(first_rebuttal은 trace를 선언 순서로 훑는다).
pub(super) fn new_claims_graph() -> Graph {
    let g = Graph::new("google:claims");
    let vouched = g.rule(google_vouches).expect("fresh graph");
    for counter in [
        g.counter(audience_mismatch),
        g.counter(unexpected_issuer),
        g.counter(invalid_exp),
        g.counter(token_expired),
        g.counter(email_not_verified),
        g.counter(missing_identity),
    ] {
        counter
            .expect("distinct rules")
            .attacks(&vouched)
            .expect("same graph");
    }
    g
}
