/// IP 목록 검사의 기준(Go `IPListSpec`). `purpose`는 목록의 쓰임("blocklist",
/// "whitelist" 등), `list`는 IP 주소들.
#[derive(Debug, Clone, Default, PartialEq)]
pub struct IPListSpec {
    pub purpose: String,
    pub list: Vec<String>,
}
