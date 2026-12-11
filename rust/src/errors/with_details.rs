use super::ServiceError;
use crate::internal::AnyMap;

/// 구조 있는 세부(필드별 검증 오류 등)를 붙이고 같은 값을 돌려준다(Go `WithDetails`).
/// `None`은 그대로 `None`이다.
pub fn with_details(err: Option<ServiceError>, details: AnyMap) -> Option<ServiceError> {
    let mut err = err?;
    err.details = Some(details);
    Some(err)
}
