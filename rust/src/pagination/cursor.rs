/// 커서 기반 목록 응답(Go `Cursor[T]`). Go의 JSON 이름은 `items`, `next_cursor`, `has_next`다
/// (serde 파생은 옮기지 않았다).
#[derive(Debug, Clone, Default, PartialEq)]
pub struct Cursor<T> {
    pub items: Vec<T>,
    pub next_cursor: String,
    pub has_next: bool,
}
