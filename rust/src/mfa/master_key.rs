/// 부를 때마다 환경 변수 `key_env`를 읽어 64자 hex로 푼다(Go `masterKey`). 없거나 형식이
/// 틀리면 오류라 부르는 쪽은 닫힌 쪽으로 실패한다.
pub(super) fn master_key(key_env: &str) -> Result<Vec<u8>, String> {
    let v = std::env::var(key_env).unwrap_or_default();
    match hex::decode(v.trim()) {
        Ok(k) if k.len() == 32 => Ok(k),
        _ => Err(format!(
            "mfa: {key_env} must be 64 hex characters (32 bytes)"
        )),
    }
}
