from __future__ import annotations

from toulmin import Context, MapContext

from .transition_context import TransitionContext
from .transition_request import TransitionRequest


def _build_state_context(req: TransitionRequest, tc: TransitionContext) -> Context:
    """요청과 문맥을 toulmin ctx로 옮긴다(Go buildStateContext). 키 이름은 Go와 같다."""
    ctx = MapContext()
    ctx.set("from", req.from_)
    ctx.set("to", req.to)
    ctx.set("event", req.event)
    ctx.set("currentState", tc.current_state)
    ctx.set("user", tc.user)
    ctx.set("resource", tc.resource)
    ctx.set("metadata", tc.metadata)
    ctx.set("userID", tc.user_id)
    ctx.set("resourceOwnerID", tc.resource_owner_id)
    return ctx
