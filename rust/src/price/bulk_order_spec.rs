/// 대량 주문 최소 수량 기준(Go `BulkOrderSpec`).
#[derive(Debug, Clone, Default, PartialEq)]
pub struct BulkOrderSpec {
    /// 대량 주문 최소 수량.
    pub min_quantity: i64,
}
