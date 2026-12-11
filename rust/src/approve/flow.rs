use super::Step;

/// 여러 단계 결재 흐름(Go `Flow`).
pub struct Flow {
    #[cfg_attr(not(test), allow(dead_code))]
    pub(super) name: String,
    pub(super) steps: Vec<Step>,
}
