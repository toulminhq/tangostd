/// 환경 변수 `key`의 값(Go `Get`). 설정되지 않았으면 "". UTF-8이 아닌 값은 잃는 변환으로 읽는다.
pub fn get(key: &str) -> String {
    std::env::var_os(key)
        .map(|v| v.to_string_lossy().into_owned())
        .unwrap_or_default()
}
