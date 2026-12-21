use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{arg, Context, Spec};

use super::arg_num::err_as_evidence;
use super::spec_of::spec_of;
use super::RegionSpec;

/// 입력 user-region이 대상 지역과 같으면 +1, 아니면 -1(Go `IsRegion`). 대상 지역은 specs 어디든
/// 있는 `RegionSpec`, 없으면 region 입력이다. 입력이 없거나 형이 틀리면 -1이고 그 오류가 증거다.
pub fn is_region(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let user_region: String = arg(ctx, specs, "user-region")?;
        let region = match spec_of::<RegionSpec>(specs) {
            Some(rs) => rs.region.clone(),
            None => arg::<String>(ctx, specs, "region")?,
        };
        if user_region != region {
            return Ok((-1.0, None));
        }
        Ok((1.0, None))
    })())
}
