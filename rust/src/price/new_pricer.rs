use toulmin::Graph;

use super::{DiscountSpec, Pricer};

/// `Pricer`를 만든다(Go `NewPricer`). `total_cap`은 선택(`None`이면 상한 없음).
pub fn new_pricer(g: Graph, total_cap: Option<DiscountSpec>) -> Pricer {
    Pricer {
        graph: g,
        total_cap,
    }
}
