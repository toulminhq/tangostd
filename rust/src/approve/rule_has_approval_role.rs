use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, find_spec, Context, Spec};

use super::num_arg::err_as_evidence;
use super::ApproverSpec;

/// approver-role이 비지 않았고 원하는 역할과 같으면 +1, 아니면 -1(Go `HasApprovalRole`).
/// 원하는 역할은 `ApproverSpec`이 붙었으면 그 `role`, 아니면 role 입력이다. 입력이 없거나
/// 형이 틀리면 -1이고 그 오류가 증거다.
pub fn has_approval_role(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let have: String = arg(ctx, specs, "approver-role")?;
        let want: String = match find_spec(specs, "ApproverSpec")
            .and_then(|s| (s.as_ref() as &dyn Any).downcast_ref::<ApproverSpec>())
        {
            Some(a) => a.role.clone(),
            None => arg(ctx, specs, "role")?,
        };
        if have.is_empty() || have != want {
            return Ok((-1.0, None));
        }
        Ok((1.0, None))
    })())
}
