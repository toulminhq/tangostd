use std::cell::RefCell;

use tangine::Graph;

use super::rule_authz_disabled::authz_disabled;
use super::rule_deny_by_default::deny_by_default;
use super::rule_policy_allows::policy_allows;

thread_local! {
    /// 인가 판정 그래프: 기본 거부를 호스트 허용이 반박하고 DISABLE_AUTHZ가 예외로 막는다.
    /// Go는 패키지 변수(시험이 바꿔 끼운다). `Graph`가 `Rc` 기반이라 스레드마다 하나다.
    pub(super) static AUTHZ_GRAPH: RefCell<Graph> = RefCell::new(build());
}

fn build() -> Graph {
    let g = Graph::new("authz:check");
    let deny = g.rule(deny_by_default).expect("authz graph");
    g.counter(policy_allows)
        .and_then(|r| r.attacks(&deny))
        .expect("authz graph");
    g.except(authz_disabled)
        .and_then(|r| r.attacks(&deny))
        .expect("authz graph");
    g
}
