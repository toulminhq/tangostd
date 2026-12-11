use std::error::Error;
use std::rc::Rc;

use sha2::{Digest, Sha256};
use toulmin::{specs_set, Context, Spec};

/// do: 32바이트 난수를 hex 64자로 쓴 불투명 일회용 토큰을 token에, 그 SHA-256 hex를 hash에
/// 쓴다(Go `NewOpaqueToken`). 저장소는 해시만 두고 받은 토큰을 다시 해시해 찾는다. 두 출력
/// 모두 선언하지 않아도 된다. 오류는 출력 쓰기 실패뿐이다.
pub fn new_opaque_token(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let mut b = [0u8; 32];
    rand::fill(&mut b);
    let token = hex::encode(b);
    let hash = hex::encode(Sha256::digest(token.as_bytes()));
    specs_set(ctx, specs, "token", Rc::new(token))?;
    specs_set(ctx, specs, "hash", Rc::new(hash))
}
