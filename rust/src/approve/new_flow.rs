use super::Flow;

/// 단계가 없는 `Flow`를 만든다(Go `NewFlow`).
pub fn new_flow(name: &str) -> Flow {
    Flow {
        name: name.to_string(),
        steps: Vec::new(),
    }
}
