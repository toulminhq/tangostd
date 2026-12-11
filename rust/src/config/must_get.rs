use super::get::get;

/// 환경 변수 `key`의 값(Go `MustGet`). 비어 있거나 설정되지 않았으면
/// `"required env var not set: <key>"`로 panic한다.
pub fn must_get(key: &str) -> String {
    let v = get(key);
    if v.is_empty() {
        panic!("required env var not set: {key}");
    }
    v
}
