use toulmin::Graph;

use super::DiscountSpec;

/// 할인 규칙을 평가해 최종 가격을 낸다(Go `Pricer`).
pub struct Pricer {
    pub(super) graph: Graph,
    pub(super) total_cap: Option<DiscountSpec>,
}
