use std::any::Any;
use std::rc::Rc;

use toulmin::{Context, MapContext};

use super::request_context::RequestContext;
use crate::internal::nil;

/// `RequestContext`를 toulmin ctx로 옮긴다(Go `buildPolicyContext`). Go에서는 `Guard`가
/// 부르는데 `Guard`를 옮기지 않아 지금은 시험만 쓴다.
#[cfg_attr(not(test), allow(dead_code))]
pub(super) fn build_policy_context(rc: &RequestContext) -> Rc<dyn Context> {
    let ctx = MapContext::new();
    ctx.set("user", rc.user.clone());
    ctx.set("clientIP", Rc::new(rc.client_ip.clone()));
    ctx.set("resourceOwnerID", Rc::new(rc.resource_owner_id.clone()));
    ctx.set("headers", Rc::new(rc.headers.clone()));
    let limiter: Rc<dyn Any> = match &rc.rate_limiter {
        Some(l) => Rc::new(l.clone()),
        None => nil(),
    };
    ctx.set("rateLimiter", limiter);
    ctx.set("metadata", Rc::new(rc.metadata.clone()));
    ctx.set("role", Rc::new(rc.role.clone()));
    ctx.set("userID", Rc::new(rc.user_id.clone()));
    ctx.set("resourceOwner", Rc::new(rc.resource_owner.clone()));
    ctx.set("ipBlocked", Rc::new(rc.ip_blocked));
    Rc::new(ctx)
}
