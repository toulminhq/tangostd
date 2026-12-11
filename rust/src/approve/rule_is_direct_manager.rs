use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, Context, Spec};

use super::num_arg::err_as_evidence;
use super::OrgTree;

/// org-tree(`Rc<dyn OrgTree>`)가 approver-id를 requester-id의 직속 상사라고 하면 +1, 아니면
/// -1(Go `IsDirectManager`). 입력이 없거나, 형이 틀리거나, nil이면 -1이고 오류가 증거다.
pub fn is_direct_manager(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let tree: Rc<dyn OrgTree> = arg(ctx, specs, "org-tree")?;
        let approver_id: String = arg(ctx, specs, "approver-id")?;
        let requester_id: String = arg(ctx, specs, "requester-id")?;
        if !tree.is_direct_manager(&approver_id, &requester_id) {
            return Ok((-1.0, None));
        }
        Ok((1.0, None))
    })())
}
