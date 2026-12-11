use super::StepResult;

/// 여러 단계 결재의 결과(Go `FlowResult`).
#[derive(Debug, Clone, Default)]
pub struct FlowResult {
    pub approved: bool,
    pub steps: Vec<StepResult>,
}
