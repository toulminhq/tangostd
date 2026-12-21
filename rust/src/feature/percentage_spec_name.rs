use std::error::Error;

use tangine::Spec;

use super::PercentageSpec;

impl Spec for PercentageSpec {
    /// 늘 `"PercentageSpec"`(Go `PercentageSpec.SpecName`).
    fn spec_name(&self) -> &str {
        "PercentageSpec"
    }

    /// percentage가 0–1이어야 한다(Go `PercentageSpec.Validate`, percentage_spec_validate.go).
    fn validate(&self) -> Result<(), Box<dyn Error>> {
        if self.percentage < 0.0 || self.percentage > 1.0 {
            return Err(format!(
                "PercentageSpec: Percentage must be between 0 and 1, got {:.6}",
                self.percentage
            )
            .into());
        }
        Ok(())
    }
}
