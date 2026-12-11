use std::error::Error;

use toulmin::Spec;

use super::MinPostsSpec;

impl Spec for MinPostsSpec {
    /// 늘 `"MinPostsSpec"`(Go `MinPostsSpec.SpecName`).
    fn spec_name(&self) -> &str {
        "MinPostsSpec"
    }

    /// min_posts가 음수면 안 된다(Go `MinPostsSpec.Validate`, min_posts_spec_validate.go).
    fn validate(&self) -> Result<(), Box<dyn Error>> {
        if self.min_posts < 0 {
            return Err(format!(
                "MinPostsSpec: MinPosts must be non-negative, got {}",
                self.min_posts
            )
            .into());
        }
        Ok(())
    }
}
