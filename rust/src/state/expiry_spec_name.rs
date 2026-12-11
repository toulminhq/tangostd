use std::error::Error;

use toulmin::Spec;

use super::ExpirySpec;

impl Spec for ExpirySpec {
    /// 늘 `"ExpirySpec"`(Go `ExpirySpec.SpecName`).
    fn spec_name(&self) -> &str {
        "ExpirySpec"
    }

    /// 늘 `Ok`: 만료 여부는 ctx에 달렸다(Go `ExpirySpec.Validate`, expiry_spec_validate.go).
    fn validate(&self) -> Result<(), Box<dyn Error>> {
        Ok(())
    }
}
