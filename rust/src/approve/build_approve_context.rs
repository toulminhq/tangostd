use std::any::Any;
use std::rc::Rc;

use toulmin::{Context, MapContext};

use super::{ApprovalContext, ApprovalRequest};
use crate::internal::nil;

/// 요청과 결재 사실을 정해진 키로 ctx에 넣는다(Go `buildApproveContext`). `budget`·`orgTree`가
/// `None`이면 nil `()`, `orgTree`는 `Rc<dyn OrgTree>`로 넣는다.
pub(super) fn build_approve_context(
    req: &ApprovalRequest,
    ac: &ApprovalContext,
) -> Rc<dyn Context> {
    let ctx = MapContext::new();
    ctx.set("amount", Rc::new(req.amount));
    ctx.set("category", Rc::new(req.category.clone()));
    ctx.set("requesterID", Rc::new(req.requester_id.clone()));
    ctx.set("description", Rc::new(req.description.clone()));
    ctx.set("requestMetadata", Rc::new(req.metadata.clone()));
    ctx.set("approver", ac.approver.clone());
    ctx.set("approverID", Rc::new(ac.approver_id.clone()));
    ctx.set("approverRole", Rc::new(ac.approver_role.clone()));
    ctx.set("approverLevel", Rc::new(ac.approver_level));
    ctx.set(
        "budget",
        match &ac.budget {
            Some(b) => Rc::new(b.clone()) as Rc<dyn Any>,
            None => nil(),
        },
    );
    ctx.set(
        "orgTree",
        match &ac.org_tree {
            Some(t) => Rc::new(t.clone()) as Rc<dyn Any>,
            None => nil(),
        },
    );
    ctx.set("metadata", Rc::new(ac.metadata.clone()));
    Rc::new(ctx)
}
