use super::ServiceError;

/// 원인 없는 `ServiceError`를 만든다(Go `New`).
pub fn new(status: i64, code: &str, message: &str) -> ServiceError {
    ServiceError {
        status,
        code: code.into(),
        message: message.into(),
        ..Default::default()
    }
}
