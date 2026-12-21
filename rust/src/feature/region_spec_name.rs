use std::error::Error;

use tangine::Spec;

use super::RegionSpec;

impl Spec for RegionSpec {
    /// 늘 `"RegionSpec"`(Go `RegionSpec.SpecName`).
    fn spec_name(&self) -> &str {
        "RegionSpec"
    }

    /// region이 비면 안 된다(Go `RegionSpec.Validate`, region_spec_validate.go).
    fn validate(&self) -> Result<(), Box<dyn Error>> {
        if self.region.is_empty() {
            return Err("RegionSpec: Region must not be empty".into());
        }
        Ok(())
    }
}
