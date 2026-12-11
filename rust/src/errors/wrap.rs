use std::error::Error;

use super::ServiceError;

/// 아래 원인을 간직한 `ServiceError`를 만든다(Go `Wrap`). 처리기는 `cause`를 기록하고
/// 클라이언트에는 status·code·message만 돌려준다.
pub fn wrap(status: i64, code: &str, message: &str, cause: Box<dyn Error>) -> ServiceError {
    ServiceError {
        status,
        code: code.into(),
        message: message.into(),
        cause: Some(cause),
        ..Default::default()
    }
}
