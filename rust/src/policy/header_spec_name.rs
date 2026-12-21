use std::error::Error;

use tangine::Spec;

use super::HeaderSpec;

impl Spec for HeaderSpec {
    /// 늘 `"HeaderSpec"`(Go `HeaderSpec.SpecName`).
    fn spec_name(&self) -> &str {
        "HeaderSpec"
    }

    /// header가 비지 않아야 한다(Go `HeaderSpec.Validate`, header_spec_validate.go).
    fn validate(&self) -> Result<(), Box<dyn Error>> {
        if self.header.is_empty() {
            return Err("HeaderSpec: header is required".into());
        }
        Ok(())
    }
}
