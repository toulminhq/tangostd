use std::error::Error;

use toulmin::Spec;

use super::ApproverSpec;

impl Spec for ApproverSpec {
    /// 늘 `"ApproverSpec"`(Go `ApproverSpec.SpecName`).
    fn spec_name(&self) -> &str {
        "ApproverSpec"
    }

    /// 늘 통과한다(Go `ApproverSpec.Validate`, approver_spec_validate.go).
    fn validate(&self) -> Result<(), Box<dyn Error>> {
        Ok(())
    }
}
