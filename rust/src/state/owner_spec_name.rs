use std::error::Error;

use tangine::Spec;

use super::OwnerSpec;

impl Spec for OwnerSpec {
    /// 늘 `"OwnerSpec"`(Go `OwnerSpec.SpecName`).
    fn spec_name(&self) -> &str {
        "OwnerSpec"
    }

    /// 늘 `Ok`: 필수 필드가 없다(Go `OwnerSpec.Validate`, owner_spec_validate.go).
    fn validate(&self) -> Result<(), Box<dyn Error>> {
        Ok(())
    }
}
