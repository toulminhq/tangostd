/// 결재자 검사 기준(Go `ApproverSpec`).
#[derive(Debug, Clone, Default, PartialEq)]
pub struct ApproverSpec {
    /// 맞춰 볼 역할(`has_approval_role`).
    pub role: String,
    /// 최소 직급(`is_above_level`).
    pub level: i64,
}
