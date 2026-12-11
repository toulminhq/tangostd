use toulmin::TraceEntry;

use super::Action;

/// 모더레이션 판정 결과(Go `ReviewResult`).
#[derive(Debug, Clone)]
pub struct ReviewResult {
    pub allowed: bool,
    pub verdict: f64,
    pub action: Action,
    pub trace: Vec<TraceEntry>,
}
