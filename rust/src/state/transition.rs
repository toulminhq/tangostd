use toulmin::Graph;

/// 등록한 전이 하나(Go `transition`).
pub(super) struct Transition {
    pub(super) from: String,
    pub(super) event: String,
    pub(super) to: String,
    pub(super) graph: Graph,
}
