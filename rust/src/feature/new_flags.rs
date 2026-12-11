use std::collections::HashMap;

use super::Flags;

/// 빈 기능 플래그 모음을 만든다(Go `NewFlags`).
pub fn new_flags() -> Flags {
    Flags {
        features: HashMap::new(),
        order: Vec::new(),
    }
}
