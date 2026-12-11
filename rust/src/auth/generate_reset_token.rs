use std::error::Error;
use std::rc::Rc;

use toulmin::{Context, Spec};

use super::new_opaque_token;

/// do: ssac 이름으로 부르는 [`new_opaque_token`](Go `GenerateResetToken`). 64자 hex 토큰을
/// token에, 선언했으면 그 SHA-256 hex를 hash에 쓴다.
pub fn generate_reset_token(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(), Box<dyn Error>> {
    new_opaque_token(ctx, specs)
}
