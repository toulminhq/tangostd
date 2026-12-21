use std::error::Error;
use std::rc::Rc;

use tangine::{arg, Context, Spec};

use super::spec_of::spec_of;
use super::{Classifier, ClassifierSpec};

/// 입력 body의 category 점수(Go `classify`). 분류기는 specs 어디든 있는 `ClassifierSpec`, 없으면
/// classifier 입력(`Rc<dyn Classifier>`)이다. 입력이 없거나 형이 틀리거나 분류기가 nil이면 오류다.
pub(super) fn classify(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
    category: &str,
) -> Result<f64, Box<dyn Error>> {
    let body: String = arg(ctx, specs, "body")?;
    let c: Option<Rc<dyn Classifier>> = match spec_of::<ClassifierSpec>(specs) {
        Some(cs) => cs.classifier.clone(),
        None => Some(arg::<Rc<dyn Classifier>>(ctx, specs, "classifier")?),
    };
    let Some(c) = c else {
        return Err("moderate: classifier is nil".into());
    };
    Ok(c.predict(&body, category))
}
