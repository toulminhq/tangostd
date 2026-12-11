/// 상태 전이 요청(Go `TransitionRequest`).
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct TransitionRequest {
    pub from: String,
    pub to: String,
    pub event: String,
}
