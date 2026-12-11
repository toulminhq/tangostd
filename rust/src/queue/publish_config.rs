/// 발행 한 번에 적용하는 옵션(Go `PublishConfig`). 밖에서 만든 백엔드가 지연·우선순위를
/// 읽어 자기 드라이버 호출로 옮길 수 있게 공개한다.
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct PublishConfig {
    /// 전달 지연(초).
    pub delay: i64,
    /// "high", "normal", "low".
    pub priority: String,
}
