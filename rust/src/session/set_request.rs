/// Set 입력 꼴(Go `SetRequest`).
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct SetRequest {
    pub key: String,
    pub value: String,
    pub ttl: i64,
}
