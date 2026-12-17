use std::error::Error;

use toulmin::Spec;

use super::DiscountSpec;

impl Spec for DiscountSpec {
    /// 늘 `"DiscountSpec"`(Go `DiscountSpec.SpecName`).
    fn spec_name(&self) -> &str {
        "DiscountSpec"
    }

    /// rate는 0–1, fixed는 0 이상이어야 한다(Go `DiscountSpec.Validate`,
    /// discount_spec_validate.go).
    fn validate(&self) -> Result<(), Box<dyn Error>> {
        if ![self.rate, self.fixed, self.min, self.max]
            .iter()
            .all(|v| v.is_finite())
        {
            return Err("price: non-finite discount field".into());
        }
        if self.rate < 0.0 || self.rate > 1.0 {
            return Err(format!(
                "DiscountSpec: Rate must be between 0 and 1, got {:.6}",
                self.rate
            )
            .into());
        }
        if self.fixed < 0.0 {
            return Err(format!(
                "DiscountSpec: Fixed must be non-negative, got {:.6}",
                self.fixed
            )
            .into());
        }
        Ok(())
    }
}
