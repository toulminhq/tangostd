use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, specs_set, Context, Spec};

use super::backup_hash::backup_hash;
use super::key_inputs::key_inputs;
use super::normalize_backup_code::normalize_backup_code;
use super::sub_key::sub_key;

/// do(Go `HashBackupCode`). 입력: user-id(int64), code(입력한 그대로; 대소문자, 하이픈, 공백,
/// 탭은 무시), key-env, domain. `"backup-code v1"` 하위 키로 만든
/// hex(HMAC-SHA256("<user-id>:<정규화한 코드>"))를 hash에 쓴다. generate_backup_codes가
/// 저장한 값이므로 부르는 쪽은 이것으로 코드를 찾는다. 없거나 잘못된 마스터 키는 오류다.
pub fn hash_backup_code(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let user_id: i64 = arg(ctx, specs, "user-id")?;
    let code: String = arg(ctx, specs, "code")?;
    let (key_env, domain) = key_inputs(ctx, specs)?;
    let key = sub_key(&key_env, &domain, "backup-code v1")?;
    let hash = backup_hash(&key, user_id, &normalize_backup_code(&code));
    specs_set(ctx, specs, "hash", Rc::new(hash))
}
