use crate::internal::AnyMap;

/// 모더레이션할 콘텐츠(Go `Content`).
#[derive(Clone, Default)]
pub struct Content {
    pub body: String,
    pub media_urls: Vec<String>,
    pub content_type: String,
    pub metadata: AnyMap,
}
