/// Get 출력 꼴(Go `GetResponse`).
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct GetResponse {
    pub found: bool,
    pub value: String,
}
