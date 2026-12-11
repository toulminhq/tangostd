use toulmin::TraceEntry;

/// 기능 평가 결과와 trace(Go `FeatureResult`).
#[derive(Debug, Clone)]
pub struct FeatureResult {
    pub name: String,
    pub enabled: bool,
    pub verdict: f64,
    pub trace: Vec<TraceEntry>,
}
