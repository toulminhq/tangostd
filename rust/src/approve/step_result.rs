use toulmin::TraceEntry;

/// 결재 단계 하나의 결과(Go `StepResult`).
#[derive(Debug, Clone, Default)]
pub struct StepResult {
    pub name: String,
    pub verdict: f64,
    pub trace: Vec<TraceEntry>,
}
