use std::error::Error;

use toulmin::EvalOption;

use super::build_feature_context::build_feature_context;
use super::{FeatureResult, Flags, UserContext};

impl Flags {
    /// 기능을 평가해 trace와 함께 돌려준다(Go `Flags.EvaluateTrace`). 결과가 없으면 verdict -1의
    /// 꺼짐이다. 등록되지 않은 기능이나 그래프 오류는 오류다.
    pub fn evaluate_trace(
        &self,
        name: &str,
        uctx: &UserContext,
    ) -> Result<FeatureResult, Box<dyn Error>> {
        let Some(g) = self.features.get(name) else {
            return Err(format!("feature not registered: {name}").into());
        };
        let ctx = build_feature_context(name, uctx);
        let opt = EvalOption {
            trace: true,
            ..Default::default()
        };
        let results = g.evaluate(&ctx, Some(&opt))?;
        let Some(first) = results.first() else {
            return Ok(FeatureResult {
                name: name.to_string(),
                enabled: false,
                verdict: -1.0,
                trace: Vec::new(),
            });
        };
        Ok(FeatureResult {
            name: name.to_string(),
            enabled: first.verdict > 0.0,
            verdict: first.verdict,
            trace: first.trace.clone(),
        })
    }
}
