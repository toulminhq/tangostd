use std::error::Error;

use toulmin::Spec;

use super::ClassifierSpec;

impl Spec for ClassifierSpec {
    /// 늘 `"ClassifierSpec"`(Go `ClassifierSpec.SpecName`).
    fn spec_name(&self) -> &str {
        "ClassifierSpec"
    }

    /// 분류기가 있어야 한다(Go `ClassifierSpec.Validate`, classifier_spec_validate.go).
    fn validate(&self) -> Result<(), Box<dyn Error>> {
        if self.classifier.is_none() {
            return Err("ClassifierSpec: Classifier must not be nil".into());
        }
        Ok(())
    }
}
