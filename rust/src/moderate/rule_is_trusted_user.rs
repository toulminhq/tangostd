use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, Spec};

use super::arg_num::{arg_num, err_as_evidence};
use super::spec_of::spec_of;
use super::TrustScoreSpec;

/// 입력 trust-score가 최소 점수 이상이면 +1, 아니면 -1(Go `IsTrustedUser`). 최소값은 specs
/// 어디든 있는 `TrustScoreSpec`, 없으면 min-score 입력이다. 두 수는 `f64`·`i64`·`isize`를
/// 받는다. 입력이 없거나 형이 틀리면 -1이고 그 오류가 증거다. Moderator에서는 trust-score를
/// 작성자에 묶는다: `InSpec{name: "trust-score", path: ["author", "TrustScore"]}`.
pub fn is_trusted_user(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let score = arg_num(ctx, specs, "trust-score")?;
        let min_score = match spec_of::<TrustScoreSpec>(specs) {
            Some(ts) => ts.min_score,
            None => arg_num(ctx, specs, "min-score")?,
        };
        if score < min_score {
            return Ok((-1.0, None));
        }
        Ok((1.0, None))
    })())
}
