use std::error::Error;

use toulmin::Spec;

use super::IPListSpec;

impl Spec for IPListSpec {
    /// 늘 `"IPListSpec"`(Go `IPListSpec.SpecName`).
    fn spec_name(&self) -> &str {
        "IPListSpec"
    }

    /// purpose가 비지 않아야 한다(Go `IPListSpec.Validate`, ip_list_spec_validate.go).
    fn validate(&self) -> Result<(), Box<dyn Error>> {
        if self.purpose.is_empty() {
            return Err("IPListSpec: Purpose is required".into());
        }
        Ok(())
    }
}
