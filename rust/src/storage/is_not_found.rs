use s3::error::S3Error;

/// 이미 없는 객체인지(Go `isNotFound`): HTTP 404이거나 오류 본문의 코드가 `NoSuchKey`인
/// 응답 오류면 참이다.
pub(super) fn is_not_found(err: &S3Error) -> bool {
    matches!(err, S3Error::HttpFailWithBody(status, body)
        if *status == 404 || body.contains("<Code>NoSuchKey</Code>"))
}
