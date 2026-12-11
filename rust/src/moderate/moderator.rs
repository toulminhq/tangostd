use toulmin::Graph;

/// 모더레이션 규칙을 평가한다(Go `Moderator`).
pub struct Moderator {
    pub(super) graph: Graph,
}
