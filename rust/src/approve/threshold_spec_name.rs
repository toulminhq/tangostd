use std::error::Error;

use tangine::Spec;

use super::ThresholdSpec;

impl Spec for ThresholdSpec {
    /// 늘 `"ThresholdSpec"`(Go `ThresholdSpec.SpecName`).
    fn spec_name(&self) -> &str {
        "ThresholdSpec"
    }

    /// max가 양수여야 한다(Go `ThresholdSpec.Validate`, threshold_spec_validate.go).
    fn validate(&self) -> Result<(), Box<dyn Error>> {
        if self.max <= 0.0 {
            return Err("ThresholdSpec: max must be positive".into());
        }
        Ok(())
    }
}
