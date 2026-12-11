/// 콘텐츠가 올라가는 채널(Go `Channel`).
#[derive(Debug, Clone, Default, PartialEq)]
pub struct Channel {
    pub id: String,
    pub r#type: String,
    pub age_gated: bool,
}
