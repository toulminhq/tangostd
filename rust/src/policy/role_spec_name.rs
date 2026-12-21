use std::error::Error;

use tangine::Spec;

use super::RoleSpec;

impl Spec for RoleSpec {
    /// 늘 `"RoleSpec"`(Go `RoleSpec.SpecName`).
    fn spec_name(&self) -> &str {
        "RoleSpec"
    }

    /// role이 비지 않아야 한다(Go `RoleSpec.Validate`, role_spec_validate.go).
    fn validate(&self) -> Result<(), Box<dyn Error>> {
        if self.role.is_empty() {
            return Err("RoleSpec: Role is required".into());
        }
        Ok(())
    }
}
