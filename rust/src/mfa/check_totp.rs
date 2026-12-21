use std::error::Error;
use std::rc::Rc;
use std::time::UNIX_EPOCH;

use tangine::{arg, specs_set, Context, Spec};

use super::consts::{TOTP_DIGITS, TOTP_PERIOD};
use super::decrypt_secret::decrypt_secret;
use super::key_inputs::key_inputs;
use super::match_step::match_step;
use super::now::now;

/// do(Go `CheckTotp`). 입력: user-id(int64), secret-enc(new_totp_secret의 암호문), code(사용자
/// 코드, 공백 무시), last-used-step(int64, 이미 받은 마지막 칸), key-env, domain. failed(bool)와
/// step(int64)을 쓴다. 6자리 숫자가 아니거나 last-used-step보다 큰 now-1..now+1 칸 어디에도
/// 맞지 않는 코드는 failed=true, step=0이다. 아니면 failed=false이고 step은 맞은 칸이며
/// 부르는 쪽이 저장소에서 원자적으로 차지한다. 풀 수 없는 비밀(없거나 틀린 키, 망가진
/// 암호문, 다른 사용자의 행)은 실패한 코드가 아니라 오류다.
pub fn check_totp(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let user_id: i64 = arg(ctx, specs, "user-id")?;
    let secret_enc: String = arg(ctx, specs, "secret-enc")?;
    let code: String = arg(ctx, specs, "code")?;
    let last_used: i64 = arg(ctx, specs, "last-used-step")?;
    let (key_env, domain) = key_inputs(ctx, specs)?;
    let key = decrypt_secret(&key_env, &domain, user_id, &secret_enc)?;
    let code = code.trim().replace(' ', "");
    let mut matched = -1;
    if code.len() == TOTP_DIGITS && code.bytes().all(|b| b.is_ascii_digit()) {
        let unix = match now().duration_since(UNIX_EPOCH) {
            Ok(d) => d.as_secs() as i64,
            Err(e) => -(e.duration().as_secs() as i64),
        };
        matched = match_step(&key, &code, unix.div_euclid(TOTP_PERIOD), last_used);
    }
    specs_set(ctx, specs, "failed", Rc::new(matched < 0))?;
    specs_set(ctx, specs, "step", Rc::new(matched.max(0)))
}
