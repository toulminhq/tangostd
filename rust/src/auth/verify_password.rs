use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{arg, opt_arg, Context, Spec};

use super::{DUMMY_HASH, ERR_NO_PASSWORD_HASH};

/// Go `bcrypt.ErrMismatchedHashAndPassword`의 글.
pub(super) const ERR_MISMATCH: &str =
    "crypto/bcrypt: hashedPassword is not the hash of the given password";

/// rule: password가 password-hash와 맞으면 +1, 아니면 -1(Go `VerifyPassword`).
/// password-hash는 선택이다. 없거나 비면(없는 계정, 비밀번호 없는 계정) [`DUMMY_HASH`]와
/// 비교해 같은 bcrypt 비용을 치르고 -1, 증거 [`ERR_NO_PASSWORD_HASH`]다. 그 밖의 -1 증거는
/// bcrypt 오류(불일치, 잘못된 해시)나 입력 오류다. 증거는 오류 글(`String`)이다. 부르는 쪽은
/// -1을 401로 바꾼다.
pub fn verify_password(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    let fail = |msg: String| -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
        Ok((-1.0, Some(Rc::new(msg))))
    };
    let hash: String = match opt_arg(ctx, specs, "password-hash") {
        Ok(h) => h,
        Err(e) => return fail(e.to_string()),
    };
    let password: String = match arg(ctx, specs, "password") {
        Ok(p) => p,
        Err(e) => return fail(e.to_string()),
    };
    if hash.is_empty() {
        let _ = bcrypt::verify(password.as_bytes(), DUMMY_HASH);
        return fail(ERR_NO_PASSWORD_HASH.into());
    }
    match bcrypt::verify(password.as_bytes(), &hash) {
        Ok(true) => Ok((1.0, None)),
        Ok(false) => fail(ERR_MISMATCH.into()),
        Err(e) => fail(e.to_string()),
    }
}
