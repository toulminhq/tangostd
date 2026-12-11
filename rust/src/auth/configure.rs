use std::sync::RwLock;

use super::Config;

pub(super) static GLOBAL_CFG: RwLock<Config> = RwLock::new(Config {
    secret_env: String::new(),
    access_ttl: std::time::Duration::ZERO,
    refresh_ttl: std::time::Duration::ZERO,
    mode: String::new(),
});

/// 패키지 JWT 설정을 정한다(Go `Configure`). 다시 부르면 마지막 값이 이긴다.
pub fn configure(cfg: Config) {
    *GLOBAL_CFG.write().unwrap_or_else(|e| e.into_inner()) = cfg;
}
