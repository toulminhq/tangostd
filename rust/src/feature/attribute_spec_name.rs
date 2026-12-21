use std::error::Error;

use tangine::Spec;

use super::AttributeSpec;

impl Spec for AttributeSpec {
    /// 늘 `"AttributeSpec"`(Go `AttributeSpec.SpecName`).
    fn spec_name(&self) -> &str {
        "AttributeSpec"
    }

    /// key가 비면 안 된다(Go `AttributeSpec.Validate`, attribute_spec_validate.go).
    fn validate(&self) -> Result<(), Box<dyn Error>> {
        if self.key.is_empty() {
            return Err("AttributeSpec: Key must not be empty".into());
        }
        Ok(())
    }
}
