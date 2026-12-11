/// 출시 비율 기준(Go `PercentageSpec`).
#[derive(Debug, Clone, Default, PartialEq)]
pub struct PercentageSpec {
    /// 출시 비율(0.0–1.0).
    pub percentage: f64,
}
