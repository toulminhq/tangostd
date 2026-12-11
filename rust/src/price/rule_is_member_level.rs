use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, find_spec, specs_get, Context, Spec};

use super::num_arg::err_as_evidence;
use super::{DiscountSpec, MemberSpec};

/// membership이 비지 않았고 원하는 등급과 같으면 +1이고 그 등급의 할인(`DiscountSpec`, 없으면
/// 증거 없음)이 증거, 아니면 -1(Go `IsMemberLevel`). 등급과 할인은 `MemberSpec`이 붙었으면 그
/// `level`·`discount`, 아니면 level 입력과 선택 discount 입력이다. 입력이 없거나 형이 틀리면
/// -1이고 그 오류가 증거다.
pub fn is_member_level(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let membership: String = arg(ctx, specs, "membership")?;
        let (level, discount): (String, Option<DiscountSpec>) = match find_spec(specs, "MemberSpec")
            .and_then(|s| (s.as_ref() as &dyn Any).downcast_ref::<MemberSpec>())
        {
            Some(m) => (m.level.clone(), m.discount.clone()),
            None => {
                let level: String = arg(ctx, specs, "level")?;
                // Go OptArg[*DiscountSpec]: 없거나 nil이면 nil.
                let discount = match specs_get(ctx, specs, "discount") {
                    Some(v) if !v.is::<()>() => Some(arg::<DiscountSpec>(ctx, specs, "discount")?),
                    _ => None,
                };
                (level, discount)
            }
        };
        if membership.is_empty() || membership != level {
            return Ok((-1.0, None));
        }
        Ok((1.0, discount.map(|d| Rc::new(d) as Rc<dyn Any>)))
    })())
}
