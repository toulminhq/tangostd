use toulmin::Graph;

use super::{Flow, Step};

impl Flow {
    /// 결재 단계를 덧붙이고 이어 부를 수 있게 자신을 돌려준다(Go `Flow.AddStep`).
    pub fn add_step(&mut self, name: &str, g: Graph) -> &mut Flow {
        self.steps.push(Step {
            name: name.to_string(),
            graph: g,
        });
        self
    }
}
