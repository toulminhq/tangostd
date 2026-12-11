use std::error::Error;

use super::{Flags, UserContext};

impl Flags {
    /// 등록 순서대로 켜진 기능 이름(Go `Flags.List`). 한 기능이라도 오류면 오류다.
    pub fn list(&self, ctx: &UserContext) -> Result<Vec<String>, Box<dyn Error>> {
        let mut enabled = Vec::new();
        for name in &self.order {
            if self.is_enabled(name, ctx)? {
                enabled.push(name.clone());
            }
        }
        Ok(enabled)
    }
}
