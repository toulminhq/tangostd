/// 진행 중이거나 끝난 프로모션(Go `Promotion`).
#[derive(Debug, Clone, Default, PartialEq)]
pub struct Promotion {
    pub name: String,
    pub active: bool,
}
