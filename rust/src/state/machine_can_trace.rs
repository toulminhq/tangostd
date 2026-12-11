use std::error::Error;

use toulmin::EvalOption;

use super::build_state_context::build_state_context;
use super::machine::Machine;
use super::trace_result::TraceResult;
use super::transition_context::TransitionContext;
use super::transition_request::TransitionRequest;

impl Machine {
    /// [`can`](Machine::can)과 같되 trace를 함께 돌려준다. 결과가 없으면 verdict -1, 빈 trace.
    pub fn can_trace(
        &self,
        req: &TransitionRequest,
        tctx: &TransitionContext,
    ) -> Result<TraceResult, Box<dyn Error>> {
        let key = format!("{}:{}", req.from, req.event);
        let Some(t) = self.transitions.get(&key) else {
            return Err(format!("no transition registered for {}:{}", req.from, req.event).into());
        };
        let ctx = build_state_context(req, tctx);
        let opt = EvalOption {
            trace: true,
            ..Default::default()
        };
        let results = t.graph.evaluate(&ctx, Some(&opt))?;
        let (verdict, trace) = match results.into_iter().next() {
            Some(r) => (r.verdict, r.trace),
            None => (-1.0, Vec::new()),
        };
        Ok(TraceResult {
            verdict,
            from: t.from.clone(),
            to: t.to.clone(),
            event: t.event.clone(),
            trace,
        })
    }
}
