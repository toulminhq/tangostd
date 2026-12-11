use std::collections::HashMap;

use super::machine::Machine;

/// 빈 [`Machine`]을 만든다.
pub fn new_machine() -> Machine {
    Machine {
        transitions: HashMap::new(),
        order: Vec::new(),
    }
}
