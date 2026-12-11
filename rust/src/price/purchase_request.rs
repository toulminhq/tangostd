use crate::internal::AnyMap;

/// 할인을 평가할 구매(Go `PurchaseRequest`).
#[derive(Clone, Default)]
pub struct PurchaseRequest {
    pub product_id: String,
    pub quantity: i64,
    pub base_price: f64,
    pub metadata: AnyMap,
}
