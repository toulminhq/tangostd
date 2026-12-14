use toulmin::EvalOption;

use super::build_moderate_context::build_moderate_context;
use super::{Action, Content, ContentContext, Moderator, ReviewResult};

impl Moderator {
    /// 콘텐츠를 판정한다(Go `Moderator.Review`). 활성 결과 중 최저 verdict가 0.3 초과면 allow, 0 초과면
    /// flag, 아니면 block이다. 결과가 없으면 verdict -1의 block이다.
    pub fn review(
        &self,
        content: &Content,
        cctx: &ContentContext,
    ) -> Result<ReviewResult, toulmin::Error> {
        let ctx = build_moderate_context(content, cctx);
        let opt = EvalOption {
            trace: true,
            ..Default::default()
        };
        let results = self.graph.evaluate(&ctx, Some(&opt))?;
        let (verdict, trace) = crate::internal::active_verdict(results);
        let action = if verdict > 0.3 {
            Action::Allow
        } else if verdict > 0.0 {
            Action::Flag
        } else {
            Action::Block
        };
        Ok(ReviewResult {
            allowed: action == Action::Allow,
            verdict,
            action,
            trace,
        })
    }
}
