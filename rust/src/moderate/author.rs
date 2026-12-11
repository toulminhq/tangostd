/// 콘텐츠 작성자(Go `Author`).
#[derive(Debug, Clone, Default, PartialEq)]
pub struct Author {
    pub id: String,
    pub verified: bool,
    pub post_count: i64,
    pub trust_score: f64,
}
