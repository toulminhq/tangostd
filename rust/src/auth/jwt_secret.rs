use super::Config;

/// 받는 HS256 서명 비밀의 최소 길이(바이트). RFC 7518 §3.2.
pub(super) const MIN_SECRET_LEN: usize = 32;

/// 매번 환경 변수 `cfg.secret_env`에서 서명 비밀을 읽는다(Go `jwtSecret`). 이름이 비었거나,
/// 값이 없거나 비었거나, [`MIN_SECRET_LEN`]바이트보다 짧으면 오류다.
pub(super) fn jwt_secret(cfg: &Config) -> Result<String, String> {
    if cfg.secret_env.is_empty() {
        return Err("auth: SecretEnv not configured".into());
    }
    let secret = std::env::var(&cfg.secret_env).unwrap_or_default();
    if secret.is_empty() {
        return Err(format!("auth: {} not set", cfg.secret_env));
    }
    if secret.len() < MIN_SECRET_LEN {
        return Err(format!(
            "auth: {} must be at least {} bytes",
            cfg.secret_env, MIN_SECRET_LEN
        ));
    }
    Ok(secret)
}
