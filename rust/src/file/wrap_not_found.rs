use std::error::Error;

use super::is_not_found::is_not_found;
use crate::errors;

/// 백엔드가 "없음"을 알리면(`is_not_found`) err를 `errors::wrap(404, "not_found",
/// "file not found", err)`로 감싸고, 다른 오류는 그대로 돌려준다(Go `wrapNotFound`).
pub(super) fn wrap_not_found(err: Box<dyn Error>) -> Box<dyn Error> {
    if is_not_found(err.as_ref()) {
        return Box::new(errors::wrap(404, "not_found", "file not found", err));
    }
    err
}
