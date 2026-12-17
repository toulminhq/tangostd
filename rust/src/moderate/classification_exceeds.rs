use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, Spec};

use super::arg_num::err_as_evidence;
use super::classify::classify;

/// category의 분류 점수가 threshold보다 큰지 판정한다.
pub fn classification_exceeds(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let category: String = toulmin::arg(ctx, specs, "category")?;
        let threshold = super::arg_num::arg_num(ctx, specs, "threshold")?;
        let score = classify(ctx, specs, &category)?;
        if !score.is_finite() {
            return Err(format!("moderate: invalid score for {category}").into());
        }
        if score <= threshold {
            return Ok((-1.0, Some(Rc::new(score) as Rc<dyn Any>)));
        }
        Ok((1.0, Some(Rc::new(score) as Rc<dyn Any>)))
    })())
}
