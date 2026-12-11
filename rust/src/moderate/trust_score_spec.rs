/// 최소 신뢰 점수 기준(Go `TrustScoreSpec`).
#[derive(Debug, Clone, Default, PartialEq)]
pub struct TrustScoreSpec {
    pub min_score: f64,
}
