/// 최소 글 수 기준(Go `MinPostsSpec`).
#[derive(Debug, Clone, Default, PartialEq)]
pub struct MinPostsSpec {
    pub min_posts: i64,
}
