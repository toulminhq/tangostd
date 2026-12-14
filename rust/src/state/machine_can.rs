use std::error::Error;

use super::build_state_context::build_state_context;
use super::machine::Machine;
use super::transition_context::TransitionContext;
use super::transition_request::TransitionRequest;

impl Machine {
    /// 전이가 허용되는지 판정해 활성 warrant의 최저 verdict를 돌려준다. 결과가 없으면 -1.
    /// 등록되지 않은 전이나 평가 오류는 `Err`(Go는 `-1, err`).
    pub fn can(
        &self,
        req: &TransitionRequest,
        tctx: &TransitionContext,
    ) -> Result<f64, Box<dyn Error>> {
        let key = format!("{}:{}", req.from, req.event);
        let Some(t) = self.transitions.get(&key) else {
            return Err(format!("no transition registered for {}:{}", req.from, req.event).into());
        };
        let ctx = build_state_context(req, tctx);
        let results = t.graph.evaluate(&ctx, None)?;
        Ok(crate::internal::active_verdict(results).0)
    }
}
