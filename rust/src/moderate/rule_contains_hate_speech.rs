use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, Spec};

use super::arg_num::err_as_evidence;
use super::classify::classify;

/// 분류기가 입력 body의 `"hate_speech"` 점수를 0.8보다 크게 내면 +1, 아니면 -1이고 증거는 점수(`f64`)다
/// (Go `ContainsHateSpeech`). 분류기는 specs 어디든 있는 `ClassifierSpec`, 없으면 classifier 입력이다.
/// 입력이 없거나 형이 틀리거나 분류기가 nil이면 -1이고 그 오류가 증거다.
pub fn contains_hate_speech(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let score = classify(ctx, specs, "hate_speech")?;
        if score <= 0.8 {
            return Ok((-1.0, Some(Rc::new(score) as Rc<dyn Any>)));
        }
        Ok((1.0, Some(Rc::new(score) as Rc<dyn Any>)))
    })())
}
