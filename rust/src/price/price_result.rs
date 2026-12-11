use toulmin::TraceEntry;

use super::DiscountSpec;

/// 가격 평가 결과(Go `PriceResult`).
#[derive(Debug, Clone, Default)]
pub struct PriceResult {
    pub base_price: f64,
    pub total_discount: f64,
    pub final_price: f64,
    pub applied_discounts: Vec<DiscountSpec>,
    pub trace: Vec<TraceEntry>,
}
