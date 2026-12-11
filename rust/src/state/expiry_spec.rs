use std::time::SystemTime;

/// 만료 검사의 만료 시각(Go `ExpirySpec`).
#[derive(Debug, Clone, PartialEq)]
pub struct ExpirySpec {
    pub expires_at: SystemTime,
}
