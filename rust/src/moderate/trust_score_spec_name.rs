use std::error::Error;

use toulmin::Spec;

use super::TrustScoreSpec;

impl Spec for TrustScoreSpec {
    /// 늘 `"TrustScoreSpec"`(Go `TrustScoreSpec.SpecName`).
    fn spec_name(&self) -> &str {
        "TrustScoreSpec"
    }

    /// min_score가 0–1이어야 한다(Go `TrustScoreSpec.Validate`, trust_score_spec_validate.go).
    fn validate(&self) -> Result<(), Box<dyn Error>> {
        if self.min_score < 0.0 || self.min_score > 1.0 {
            return Err(format!(
                "TrustScoreSpec: MinScore must be between 0 and 1, got {:.6}",
                self.min_score
            )
            .into());
        }
        Ok(())
    }
}
