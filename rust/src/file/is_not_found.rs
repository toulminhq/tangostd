use std::error::Error;
use std::io;

use s3::error::S3Error;

/// 백엔드의 "없음"인지(Go `isNotFound`): 원인 사슬(`source()`) 어딘가에 `NotFound` 종류의
/// `io::Error`(로컬)가 있거나, HTTP 404이거나 오류 본문의 코드가 `NoSuchKey`인 `S3Error`가
/// 있으면 참이다.
pub(super) fn is_not_found(err: &(dyn Error + 'static)) -> bool {
    let mut cur = Some(err);
    while let Some(e) = cur {
        if let Some(io) = e.downcast_ref::<io::Error>() {
            if io.kind() == io::ErrorKind::NotFound {
                return true;
            }
            // io::Error::other(inner)의 source()는 inner를 건너뛰므로 직접 내려간다.
            if let Some(inner) = io.get_ref() {
                if is_not_found(inner) {
                    return true;
                }
            }
        }
        if let Some(S3Error::HttpFailWithBody(status, body)) = e.downcast_ref::<S3Error>() {
            if *status == 404 || body.contains("<Code>NoSuchKey</Code>") {
                return true;
            }
        }
        cur = e.source();
    }
    false
}
