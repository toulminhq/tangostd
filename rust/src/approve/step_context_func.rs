use super::ApprovalContext;

/// 단계 이름으로 그 단계의 `ApprovalContext`를 만든다(Go `StepContextFunc`).
pub type StepContextFunc<'a> = dyn Fn(&str) -> ApprovalContext + 'a;
