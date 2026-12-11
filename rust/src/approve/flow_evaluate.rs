use toulmin::{EvalOption, TraceEntry};

use super::build_approve_context::build_approve_context;
use super::{Flow, FlowResult, StepContextFunc, StepResult};

impl Flow {
    /// 단계를 차례로 평가한다(Go `Flow.Evaluate`). 모든 단계가 verdict > 0이어야 승인이고,
    /// 처음 실패한 단계에서 멈춘다. 결과가 없는 단계는 verdict -1이다. 그래프 평가 오류는
    /// 그대로 돌려준다.
    pub fn evaluate(
        &self,
        req: &super::ApprovalRequest,
        ctx_builder: &StepContextFunc<'_>,
    ) -> Result<FlowResult, toulmin::Error> {
        let mut result = FlowResult {
            approved: true,
            steps: Vec::new(),
        };
        let opt = EvalOption {
            trace: true,
            ..Default::default()
        };
        for step in &self.steps {
            let step_ctx = ctx_builder(&step.name);
            let ctx = build_approve_context(req, &step_ctx);
            let results = step.graph.evaluate(&ctx, Some(&opt))?;
            let (verdict, trace): (f64, Vec<TraceEntry>) = match results.first() {
                Some(r) => (r.verdict, r.trace.clone()),
                None => (-1.0, Vec::new()),
            };
            result.steps.push(StepResult {
                name: step.name.clone(),
                verdict,
                trace,
            });
            if verdict <= 0.0 {
                result.approved = false;
                return Ok(result);
            }
        }
        Ok(result)
    }
}
