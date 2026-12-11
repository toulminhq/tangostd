use toulmin::Graph;

/// 결재 단계 하나(Go `Step`).
#[derive(Clone)]
pub struct Step {
    pub name: String,
    pub graph: Graph,
}
