/// 오프셋 기반 목록 응답(Go `Page[T]`). Go의 JSON 이름은 `items`, `total`이다(serde 파생은
/// 옮기지 않았다).
#[derive(Debug, Clone, Default, PartialEq)]
pub struct Page<T> {
    pub items: Vec<T>,
    pub total: i64,
}
