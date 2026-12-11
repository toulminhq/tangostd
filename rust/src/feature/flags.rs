use std::collections::HashMap;

use toulmin::Graph;

/// 기능 플래그 그래프 모음(Go `Flags`). `order`는 등록 순서다.
pub struct Flags {
    pub(super) features: HashMap<String, Graph>,
    pub(super) order: Vec<String>,
}
