use std::collections::HashSet;
use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, specs_set, Context, Spec};

use super::backup_hash::backup_hash;
use super::consts::BACKUP_CODE_COUNT;
use super::encodings::lower_b32;
use super::key_inputs::key_inputs;
use super::sub_key::sub_key;

/// do(Go `GenerateBackupCodes`). 입력: user-id(int64), key-env, domain. codes(`Vec<String>`,
/// 서로 다른 `"xxxxx-xxxxx"` 소문자 base32 코드 10개, 각 50비트; 한 번만 보여 준다)와
/// hashes(`Vec<String>`, 같은 순서로 각 코드의 hash_backup_code 해시; 이것만 저장한다)를
/// 쓴다. 없거나 잘못된 마스터 키는 오류다.
pub fn generate_backup_codes(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(), Box<dyn Error>> {
    let user_id: i64 = arg(ctx, specs, "user-id")?;
    let (key_env, domain) = key_inputs(ctx, specs)?;
    let key = sub_key(&key_env, &domain, "backup-code v1")?;
    let (codes, hashes) = make_codes(&key, user_id, &mut |b| rand::fill(b));
    specs_set(ctx, specs, "codes", Rc::new(codes))?;
    specs_set(ctx, specs, "hashes", Rc::new(hashes))
}

/// 난수 원천 `fill`에서 7바이트씩 읽어 겹치지 않는 코드 10개와 그 해시를 만든다. Go는
/// 시험에서 `crypto/rand.Reader`를 바꾸지만 Rust는 원천을 인자로 받는다.
pub(super) fn make_codes(
    key: &[u8],
    user_id: i64,
    fill: &mut dyn FnMut(&mut [u8]),
) -> (Vec<String>, Vec<String>) {
    let mut codes = Vec::with_capacity(BACKUP_CODE_COUNT);
    let mut hashes = Vec::with_capacity(BACKUP_CODE_COUNT);
    let mut seen = HashSet::new();
    while codes.len() < BACKUP_CODE_COUNT {
        let mut b = [0u8; 7];
        fill(&mut b);
        let s = lower_b32(&b)[..10].to_string();
        if !seen.insert(s.clone()) {
            continue;
        }
        codes.push(format!("{}-{}", &s[..5], &s[5..]));
        hashes.push(backup_hash(key, user_id, &s));
    }
    (codes, hashes)
}
