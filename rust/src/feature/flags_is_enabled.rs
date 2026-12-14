use std::error::Error;

use super::build_feature_context::build_feature_context;
use super::{Flags, UserContext};

impl Flags {
    /// 기능이 이 사용자에게 켜졌는가(Go `Flags.IsEnabled`): 활성 결과의 최저 verdict > 0. 결과가 없으면
    /// 꺼짐이다. 등록되지 않은 기능(`feature not registered: <name>`)이나 그래프 오류는 오류다.
    pub fn is_enabled(&self, name: &str, uctx: &UserContext) -> Result<bool, Box<dyn Error>> {
        let Some(g) = self.features.get(name) else {
            return Err(format!("feature not registered: {name}").into());
        };
        let ctx = build_feature_context(name, uctx);
        let results = g.evaluate(&ctx, None)?;
        Ok(crate::internal::active_verdict(results).0 > 0.0)
    }
}
