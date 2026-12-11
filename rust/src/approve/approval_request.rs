use crate::internal::AnyMap;

/// 결재 요청(Go `ApprovalRequest`).
#[derive(Clone, Default)]
pub struct ApprovalRequest {
    pub amount: f64,
    pub category: String,
    pub requester_id: String,
    pub description: String,
    pub metadata: AnyMap,
}
