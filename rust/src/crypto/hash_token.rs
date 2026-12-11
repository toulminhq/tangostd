use std::error::Error;
use std::rc::Rc;

use sha2::{Digest, Sha256};
use toulmin::{arg, specs_set, Context, Spec};

/// token의 SHA-256을 소문자 hex 64자로 hash에 쓰는 do(Go `HashToken`). 재설정·확인·불투명
/// 세션 토큰은 이 해시로만 저장하고, 내민 토큰을 해시해 찾는다.
pub fn hash_token(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let token: String = arg(ctx, specs, "token")?;
    let sum = Sha256::digest(token.as_bytes());
    specs_set(ctx, specs, "hash", Rc::new(hex::encode(sum)))
}
