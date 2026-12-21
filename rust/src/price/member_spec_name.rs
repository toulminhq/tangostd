use std::error::Error;

use tangine::Spec;

use super::MemberSpec;

impl Spec for MemberSpec {
    /// 늘 `"MemberSpec"`(Go `MemberSpec.SpecName`).
    fn spec_name(&self) -> &str {
        "MemberSpec"
    }

    /// level이 비면 안 된다(Go `MemberSpec.Validate`, member_spec_validate.go).
    fn validate(&self) -> Result<(), Box<dyn Error>> {
        if self.level.is_empty() {
            return Err("MemberSpec: Level must not be empty".into());
        }
        Ok(())
    }
}
