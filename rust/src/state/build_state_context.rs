use std::rc::Rc;

use toulmin::{Context, MapContext};

use super::transition_context::TransitionContext;
use super::transition_request::TransitionRequest;

/// 전이 요청과 요청별 사실을 toulmin ctx로 옮긴다.
pub(super) fn build_state_context(
    req: &TransitionRequest,
    tc: &TransitionContext,
) -> Rc<dyn Context> {
    let ctx = MapContext::new();
    ctx.set("from", Rc::new(req.from.clone()));
    ctx.set("to", Rc::new(req.to.clone()));
    ctx.set("event", Rc::new(req.event.clone()));
    ctx.set("currentState", Rc::new(tc.current_state.clone()));
    ctx.set("user", tc.user.clone());
    ctx.set("resource", tc.resource.clone());
    ctx.set("metadata", Rc::new(tc.metadata.clone()));
    ctx.set("userID", Rc::new(tc.user_id.clone()));
    ctx.set("resourceOwnerID", Rc::new(tc.resource_owner_id.clone()));
    Rc::new(ctx)
}
