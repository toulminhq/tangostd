use toulmin::TraceEntry;

/// 전이 판정 결과와 trace(Go `TraceResult`).
#[derive(Debug, Clone)]
pub struct TraceResult {
    pub verdict: f64,
    pub from: String,
    pub to: String,
    pub event: String,
    pub trace: Vec<TraceEntry>,
}
