use std::error::Error;
use std::fmt;

use crate::internal::AnyMap;

/// 서비스 계층이 돌려주는 표준 오류(Go `ServiceError`). HTTP 처리기는
/// `err.downcast_ref::<ServiceError>()`로 꺼내 `status`와 본문(message·code·details)으로
/// 답한다. `cause`는 서버 쪽 기록용이라 클라이언트에 내보내지 않는다.
#[derive(Default)]
pub struct ServiceError {
    /// 돌려줄 HTTP 상태.
    pub status: i64,
    /// 기계가 읽는 코드(예: `credit_insufficient`).
    pub code: String,
    /// 사람이 읽는 중립 메시지.
    pub message: String,
    /// 선택 세부(검증 필드 오류 등).
    pub details: Option<AnyMap>,
    /// 내부 원인(서버 쪽 전용).
    pub cause: Option<Box<dyn Error>>,
}

impl fmt::Debug for ServiceError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.debug_struct("ServiceError")
            .field("status", &self.status)
            .field("code", &self.code)
            .field("message", &self.message)
            .field(
                "details",
                &self.details.as_ref().map(|d| crate::internal::fmt_v(d)),
            )
            .field("cause", &self.cause.as_ref().map(|c| c.to_string()))
            .finish()
    }
}

/// `message`를 돌려준다(Go `Error()`).
impl fmt::Display for ServiceError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(&self.message)
    }
}

/// `source()`가 `cause`를 내놓아 원인 사슬을 따라갈 수 있다(Go `Unwrap`).
impl Error for ServiceError {
    fn source(&self) -> Option<&(dyn Error + 'static)> {
        self.cause.as_deref()
    }
}
