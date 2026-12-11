/// 요청 제한 판단(Go `RateLimiter` 인터페이스). ctx·입력에는 `Rc<dyn RateLimiter>`로 넣는다.
pub trait RateLimiter {
    /// `key`(보통 클라이언트 IP)가 제한에 걸렸으면 참.
    fn is_limited(&self, key: &str) -> bool;
}
