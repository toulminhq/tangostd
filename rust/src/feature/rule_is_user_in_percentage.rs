use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, Context, Spec};

use super::arg_num::{arg_num, err_as_evidence};
use super::hash_percentage::hash_percentage;
use super::spec_of::spec_of;
use super::PercentageSpec;

/// 입력 user-id의 결정적 해시가 출시 비율(0.0–1.0)보다 작으면 +1, 아니면 -1(Go
/// `IsUserInPercentage`; 난수가 아니다). 비율은 specs 어디든 있는 `PercentageSpec`, 없으면
/// percentage 입력(`f64`·`i64`·`isize`)이다. 입력이 없거나 형이 틀리면 -1이고 그 오류가 증거다.
pub fn is_user_in_percentage(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let id: String = arg(ctx, specs, "user-id")?;
        let pct = match spec_of::<PercentageSpec>(specs) {
            Some(ps) => ps.percentage,
            None => arg_num(ctx, specs, "percentage")?,
        };
        if hash_percentage(&id) >= pct {
            return Ok((-1.0, None));
        }
        Ok((1.0, None))
    })())
}
