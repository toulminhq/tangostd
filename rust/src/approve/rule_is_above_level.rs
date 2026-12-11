use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{find_spec, Context, Spec};

use super::num_arg::{err_as_evidence, num_arg};
use super::ApproverSpec;

/// approver-level이 최소 직급 이상이면 +1, 아니면 -1(Go `IsAboveLevel`). 최소 직급은
/// `ApproverSpec`이 붙었으면 그 `level`, 아니면 level 입력이다. 두 수는 `i64`·`isize`·`f64`
/// 어느 것이든 된다. 입력이 없거나 형이 틀리면 -1이고 그 오류가 증거다.
pub fn is_above_level(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let have = num_arg(ctx, specs, "approver-level")?;
        let min_level = match find_spec(specs, "ApproverSpec")
            .and_then(|s| (s.as_ref() as &dyn Any).downcast_ref::<ApproverSpec>())
        {
            Some(a) => a.level as f64,
            None => num_arg(ctx, specs, "level")?,
        };
        if have < min_level {
            return Ok((-1.0, None));
        }
        Ok((1.0, None))
    })())
}
