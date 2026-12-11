use toulmin::Graph;

use super::machine::Machine;
use super::transition::Transition;

impl Machine {
    /// 전이 그래프를 등록한다. `g`는 핸들이라 등록 뒤에 고쳐도 같은 그래프다(Go `*Graph`).
    pub fn add(&mut self, from: &str, event: &str, to: &str, g: &Graph) {
        let key = format!("{from}:{event}");
        self.transitions.insert(
            key.clone(),
            Transition {
                from: from.to_string(),
                event: event.to_string(),
                to: to.to_string(),
                graph: g.clone(),
            },
        );
        self.order.push(key);
    }
}
