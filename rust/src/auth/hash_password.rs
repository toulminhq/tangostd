use std::error::Error;
use std::rc::Rc;

use bcrypt::{hash_with_result, Version};
use toulmin::{arg, specs_set, Context, Spec};

/// Go `bcrypt.DefaultCost`(Rust bcrypt crate의 `DEFAULT_COST`는 12라 쓰지 않는다).
pub(super) const BCRYPT_COST: u32 = 10;

/// do: password를 bcrypt(cost 10, `$2a$`)로 해시해 hashed-password로 쓴다(Go `HashPassword`).
/// 72바이트를 넘는 password는 오류다(Go `bcrypt.ErrPasswordTooLong`).
pub fn hash_password(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let password: String = arg(ctx, specs, "password")?;
    if password.len() > 72 {
        return Err("bcrypt: password length exceeds 72 bytes".into());
    }
    let hash =
        hash_with_result(password.as_bytes(), BCRYPT_COST)?.format_for_version(Version::TwoA);
    specs_set(ctx, specs, "hashed-password", Rc::new(hash))
}
