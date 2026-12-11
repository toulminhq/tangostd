use std::any::Any;
use std::collections::HashMap;
use std::rc::Rc;

use super::rate_limiter::RateLimiter;
use crate::internal::AnyMap;

/// 정책 판정에 쓰는 요청별 사실(Go `RequestContext`). Go `any`의 nil은 `Rc::new(())`, nil
/// `RateLimiter`는 `None`.
#[derive(Clone)]
pub struct RequestContext {
    pub user: Rc<dyn Any>,
    pub client_ip: String,
    pub resource_owner_id: String,
    pub headers: HashMap<String, String>,
    pub rate_limiter: Option<Rc<dyn RateLimiter>>,
    pub metadata: AnyMap,
    pub role: String,
    pub user_id: String,
    pub resource_owner: String,
    pub ip_blocked: bool,
}
