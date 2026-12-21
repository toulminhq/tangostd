use std::error::Error;

use tangine::Spec;

use super::BulkOrderSpec;

impl Spec for BulkOrderSpec {
    /// 늘 `"BulkOrderSpec"`(Go `BulkOrderSpec.SpecName`).
    fn spec_name(&self) -> &str {
        "BulkOrderSpec"
    }

    /// min_quantity가 양수여야 한다(Go `BulkOrderSpec.Validate`, bulk_order_spec_validate.go).
    fn validate(&self) -> Result<(), Box<dyn Error>> {
        if self.min_quantity <= 0 {
            return Err(format!(
                "BulkOrderSpec: MinQuantity must be positive, got {}",
                self.min_quantity
            )
            .into());
        }
        Ok(())
    }
}
